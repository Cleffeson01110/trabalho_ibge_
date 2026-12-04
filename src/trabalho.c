#include "ibge_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#define MAX 7000
#define PAU 2409407
#define MOSSORO 2408003
#define NATAL 2408102
#define JOAO 2507507
#define LIMITE_Q3 100.0
#define LIMITE_Q5 20.0
#define LIMITE_Q6 30.0
#define LIMITE_Q7 15.0
#define TOP_Q2 10

static Municipio cidades[MAX];
static int n;
static int codigos[MAX], nc, filtro;
static int falhou;

/* Distância em linha reta, não rodoviária. */
static double distancia(const Municipio *a, const Municipio *b) {
    const double rad = 3.14159265358979323846 / 180.0;
    double p = a->latitude*rad, q = b->latitude*rad;
    double x = sin((q-p)/2), y = sin((b->longitude-a->longitude)*rad/2);
    double h = x*x + cos(p)*cos(q)*y*y;
    h = fmax(0.0, fmin(1.0,h));
    return 6371.0 * 2 * atan2(sqrt(h),sqrt(1-h));
}
static int obter(int codigo, Municipio *m) {
    char arquivo[100];
    snprintf(arquivo,sizeof arquivo,"dados/%d.bin",codigo);
    FILE *f=fopen(arquivo,"rb");
    if(f) { int ok=fread(m,sizeof *m,1,f)==1; fclose(f); if(ok && m->codigo==codigo) return 1; }
    IbgeStatus s=ibgeBuscarMunicipio(codigo,m);
    if(s!=IBGE_OK) { fprintf(stderr,"Falha %d: %s\n",codigo,ibgeStatusMensagem(s)); return 0; }
    f=fopen(arquivo,"wb"); if(f){ fwrite(m,sizeof *m,1,f); fclose(f); }
    return 1;
}
static int callback(int codigo,const char *nome,void *ctx) {
    (void)nome; (void)ctx;
    int uf=codigo/100000;
    if(filtro==1 && uf!=24) return 1;
    if(filtro==2 && uf!=24 && uf!=25 && uf!=23) return 1;
    if(nc==MAX){falhou=1;return 0;}
    codigos[nc++]=codigo; return 1;
}
/* Lista primeiro os códigos; consulta coordenadas depois, fora do callback. */
static int carregar(int tipo) {
    n=nc=falhou=0; filtro=tipo;
    char arq[80]; snprintf(arq,sizeof arq,"dados/lista%d.txt",tipo);
    FILE *f=fopen(arq,"r");
    if(f){ while(nc<MAX && fscanf(f,"%d",&codigos[nc])==1) nc++; fclose(f); }
    if(!nc){
        IbgeStatus s=ibgeListarMunicipios(callback,NULL);
        if(s!=IBGE_OK || falhou || !nc){fprintf(stderr,"Não foi possível listar municípios: %s\n",ibgeStatusMensagem(s));return 0;}
        f=fopen(arq,"w"); if(f){for(int i=0;i<nc;i++)fprintf(f,"%d\n",codigos[i]);fclose(f);}
    }
    for(int i=0;i<nc;i++){
        if(i%50==0) fprintf(stderr,"Carregando %d/%d\n",i,nc);
        if(!obter(codigos[i],&cidades[n])){fprintf(stderr,"Consulta incompleta; execute novamente para retomar do cache.\n");return 0;}
        n++;
    }
    return 1;
}
static int indice(int codigo){for(int i=0;i<n;i++)if(cidades[i].codigo==codigo)return i;return -1;}
static void mostrar(const Municipio *m){printf("%s (%s), código %d, latitude %.6f, longitude %.6f\n",m->nome,m->uf,m->codigo,m->latitude,m->longitude);}
static int q1(void){Municipio a,b;if(!obter(PAU,&a)||!obter(MOSSORO,&b))return 0;mostrar(&a);mostrar(&b);printf("Distância de grande círculo: %.2f km (não rodoviária).\n",distancia(&a,&b));return 1;}
typedef struct{int i;double d;} Par;
static int comparar(const void *a,const void *b){double x=((const Par*)a)->d,y=((const Par*)b)->d;return (x>y)-(x<y);}
static int q2(void){
    if(!carregar(2))return 0;
    int a=indice(PAU);if(a<0)return 0;
    Par v[MAX];int k=0;
    for(int i=0;i<n;i++)if(i!=a)v[k++]=(Par){i,distancia(&cidades[a],&cidades[i])};
    qsort(v,k,sizeof *v,comparar);
    for(int i=0;i<k&&i<TOP_Q2;i++){Municipio *m=&cidades[v[i].i];printf("%d. %s/%s (%d): %.2f km\n",i+1,m->nome,m->uf,m->codigo,v[i].d);}return 1;
}
static int q3(void){
    if(!carregar(1))return 0;
    int a=indice(PAU),b=indice(MOSSORO),k=0;if(a<0||b<0)return 0;
    for(int i=0;i<n;i++){double x=distancia(&cidades[b],&cidades[i]),y=distancia(&cidades[a],&cidades[i]);if(x<=LIMITE_Q3&&y<=LIMITE_Q3){printf("%s: Mossoró %.2f km; Pau dos Ferros %.2f km\n",cidades[i].nome,x,y);k++;}}
    printf("Total: %d municípios\n",k);return 1;
}
/* O grafo é implícito: distância <= limite significa que existe aresta. */
static void caminho(int a,int b,const int *pai){
    int rota[MAX],k=0;for(int i=b;i!=-1&&k<n;i=pai[i]){rota[k++]=i;if(i==a)break;}
    if(!k||rota[k-1]!=a){puts("Caminho inválido.");return;}
    double total=0;printf("%s/%s\n",cidades[a].nome,cidades[a].uf);
    for(int j=k-2;j>=0;j--){int u=rota[j+1],v=rota[j];double d=distancia(&cidades[u],&cidades[v]);total+=d;printf("  -> %s/%s: %.2f km\n",cidades[v].nome,cidades[v].uf,d);}printf("Total: %.2f km\n",total);
}
static int q5(void){
    if(!carregar(1))return 0;
    int a=indice(PAU),b=indice(NATAL);if(a<0||b<0)return 0;
    int fila[MAX],pai[MAX],visitado[MAX]={0},ini=0,fim=0;
    for(int i=0;i<n;i++)pai[i]=-1;
    fila[fim++]=a;visitado[a]=1;
    while(ini<fim){int u=fila[ini++];if(u==b)break;for(int v=0;v<n;v++)if(!visitado[v]&&distancia(&cidades[u],&cidades[v])<=LIMITE_Q5){visitado[v]=1;pai[v]=u;fila[fim++]=v;}}
    if(visitado[b])caminho(a,b,pai);else printf("Não existe rota com conexões de até %.2f km.\n",LIMITE_Q5);return 1;
}
/* Dijkstra: minimiza a soma dos pesos; modo gargalo minimiza a maior aresta. */
static double dijkstra(int a,int b,double limite,int gargalo,int *pai){
    double d[MAX];int fechado[MAX]={0};
    for(int i=0;i<n;i++){d[i]=DBL_MAX;pai[i]=-1;}d[a]=0;
    for(int k=0;k<n;k++){
        int u=-1;for(int i=0;i<n;i++)if(!fechado[i]&&(u<0||d[i]<d[u]))u=i;
        if(u<0||d[u]==DBL_MAX)break;
        fechado[u]=1;if(u==b)break;
        for(int v=0;v<n;v++)if(!fechado[v]){double w=distancia(&cidades[u],&cidades[v]);if(w>limite)continue;double alt=gargalo?fmax(d[u],w):d[u]+w;if(alt<d[v]){d[v]=alt;pai[v]=u;}}
    }return d[b];
}
static int q6(void){
    if(!carregar(2))return 0;
    int a=indice(PAU),b=indice(JOAO),pai[MAX];if(a<0||b<0)return 0;
    if(dijkstra(a,b,LIMITE_Q6,0,pai)!=DBL_MAX)caminho(a,b,pai);
    else {printf("Sem caminho com %.2f km.\n",LIMITE_Q6);double minimo=dijkstra(a,b,DBL_MAX,1,pai);printf("Menor limite capaz de conectar as cidades: %.9f km (aproximado).\n",minimo);puts("Uma rota que minimiza a maior aresta:");caminho(a,b,pai);}return 1;
}
static int q7(void){
    if(!carregar(0))return 0;
    int grau[MAX]={0},fora[MAX]={0},maior[100];for(int i=0;i<100;i++)maior[i]=-1;
    /* Cada par é examinado uma vez; ambos os vértices recebem +1. */
    for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(distancia(&cidades[i],&cidades[j])<=LIMITE_Q7){grau[i]++;grau[j]++;if(strcmp(cidades[i].uf,cidades[j].uf)){fora[i]++;fora[j]++;}}
    for(int i=0;i<n;i++){int uf=cidades[i].codigo/100000;if(grau[i]>maior[uf])maior[uf]=grau[i];}
    for(int uf=0;uf<100;uf++)for(int i=0;i<n;i++)if(cidades[i].codigo/100000==uf&&grau[i]==maior[uf])printf("%s | %s | %d | %d vizinhos | %d de outra UF\n",cidades[i].uf,cidades[i].nome,cidades[i].codigo,grau[i],fora[i]);
    return 1;
}
/* Os 19 pontos da tabela do enunciado: coordenadas obtidas pelo professor com a biblioteca. */
typedef struct {int codigo;const char *nome;double lat,lon;} Ponto;
static const Ponto pontos[]={
{2400109,"Acari",-6.423950,-36.639350},{2400208,"Assú",-5.592250,-37.005600},{2400307,"Afonso Bezerra",-5.484150,-36.650150},{2400406,"Água Nova",-6.208850,-38.314950},{2400505,"Alexandria",-6.365650,-37.984400},{2400604,"Almino Afonso",-6.156850,-37.748900},{2400703,"Alto do Rodrigues",-5.342750,-36.687700},{2400802,"Angicos",-5.642400,-36.516700},{2400901,"Antônio Martins",-6.213250,-37.920050},{2401008,"Apodi",-5.628800,-37.865950},{2401107,"Areia Branca",-5.021650,-37.004300},{2401206,"Arez",-6.195250,-35.204450},{2401404,"Baía Formosa",-6.419300,-35.047900},{2401453,"Baraúna",-5.081900,-37.627650},{2401503,"Barcelona",-5.985350,-35.933300},{2401602,"Bento Fernandes",-5.670900,-35.786900},{2401651,"Bodó",-5.954100,-36.440700},{2401701,"Bom Jesus",-6.005900,-35.593800},{2401800,"Brejinho",-6.215850,-35.387900}};
#define T 19
#define M 18
static void mapa(const Municipio *m,const int *r,double total){
    FILE *f=fopen("resultados/mapa_q8.html","w");if(!f){perror("mapa");return;}
    fprintf(f,"<!doctype html><html lang='pt-BR'><meta charset='utf-8'><title>Rota Q8</title><style>body{font:16px system-ui;margin:30px}svg{width:100%%;max-width:950px;background:#eef4f8}td{padding:4px 12px}</style><h1>Questão 8 — rota geográfica</h1><p>Distância total: %.2f km. Projeção de longitude e latitude; não representa rodovias.</p><svg viewBox='0 0 960 500' xmlns='http://www.w3.org/2000/svg'><polyline fill='none' stroke='#2463a8' stroke-width='2.5' points='",total);
    for(int i=0;i<=T;i++)fprintf(f,"%.2f,%.2f ",70+(m[r[i]].longitude+38.5)*240,60+(-5-m[r[i]].latitude)*240);
    fputs("'/>",f);
    for(int i=0;i<T;i++){double x=70+(m[r[i]].longitude+38.5)*240,y=60+(-5-m[r[i]].latitude)*240;fprintf(f,"<circle cx='%f' cy='%f' r='9' fill='#133d65'><title>%s</title></circle><text x='%f' y='%f' fill='white' text-anchor='middle' font-size='10'>%d</text>",x,y,m[r[i]].nome,x,y+3,i+1);}
    fputs("</svg><p>Números indicam a ordem de visita. Passe o mouse sobre os pontos para ver os nomes.</p><table><tr><th>Ordem</th><th>Município</th><th>Trecho (km)</th></tr>",f);
    for(int i=0;i<=T;i++)fprintf(f,"<tr><td>%d</td><td>%s</td><td>%.2f</td></tr>",i+1,m[r[i]].nome,i?distancia(&m[r[i-1]],&m[r[i]]):0.0);
    fputs("</table></html>",f);fclose(f);
}
/* Held-Karp: dp[mascara][j] = menor custo saindo de Acari, visitando
   o conjunto mascara e terminando em j+1. Acari não ocupa um bit. */
static int q8(int offline){
    Municipio m[T]={0};double w[T][T];
    for(int i=0;i<T;i++){if(!offline){if(!obter(pontos[i].codigo,&m[i]))return 0;}else{m[i].codigo=pontos[i].codigo;strcpy(m[i].nome,pontos[i].nome);strcpy(m[i].uf,"RN");m[i].latitude=pontos[i].lat;m[i].longitude=pontos[i].lon;}}
    printf("Fonte: %s\n",offline?"tabela de coordenadas do enunciado":"biblioteca IBGE (consulta/cache)");
    for(int i=0;i<T;i++)for(int j=0;j<T;j++)w[i][j]=distancia(&m[i],&m[j]);
    unsigned estados=1u<<M,full=estados-1;size_t tam=(size_t)estados*M;
    double *dp=malloc(tam*sizeof *dp);signed char *pai=malloc(tam*sizeof *pai);
    if(!dp||!pai){free(dp);free(pai);return 0;}
    for(size_t i=0;i<tam;i++){dp[i]=DBL_MAX;pai[i]=-1;}
    for(int j=0;j<M;j++)dp[(size_t)(1u<<j)*M+j]=w[0][j+1];
    for(unsigned s=1;s<estados;s++)for(int j=0;j<M;j++)if(s&(1u<<j)){
        unsigned prev=s^(1u<<j);if(!prev)continue;size_t pos=(size_t)s*M+j;
        for(int k=0;k<M;k++)if(prev&(1u<<k)){double alt=dp[(size_t)prev*M+k]+w[k+1][j+1];if(alt<dp[pos]){dp[pos]=alt;pai[pos]=(signed char)k;}}
    }
    double total=DBL_MAX;int fim=-1,r[T+1];
    for(int j=0;j<M;j++){double alt=dp[(size_t)full*M+j]+w[j+1][0];if(alt<total){total=alt;fim=j;}}
    r[0]=r[T]=0;unsigned s=full;
    for(int i=T-1;i>=1;i--){r[i]=fim+1;int p=pai[(size_t)s*M+fim];s^=1u<<fim;fim=p;}
    free(dp);free(pai);printf("1. %s\n",m[0].nome);
    for(int i=1;i<=T;i++)printf("%d. %s: %.2f km\n",i+1,m[r[i]].nome,w[r[i-1]][r[i]]);
    printf("Distância total ótima: %.2f km\n",total);mapa(m,r,total);return 1;
}
static int executar(int q,int offline){printf("\n=== Questão %d ===\n",q);switch(q){case 1:return q1();case 2:return q2();case 3:return q3();case 5:return q5();case 6:return q6();case 7:return q7();case 8:return q8(offline);default:puts("Questão inexistente.");return 0;}}
int main(int argc,char **argv){
    if(argc>1){if(!strcmp(argv[1],"teste")){Municipio a={.latitude=-5.801900,.longitude=-35.222700},b={.latitude=-6.102950,.longitude=-38.158300};double d=distancia(&a,&b);printf("Natal - Pau dos Ferros: %.2f km\n",d);return !(fabs(d-326.38)<0.1 && distancia(&a,&a)==0 && fabs(d-distancia(&b,&a))<1e-9);}
        return executar(atoi(argv[1]),argc>2&&!strcmp(argv[2],"--tabela"))?0:1;}
    int q;for(;;){printf("\n1, 2, 3, 5, 6, 7, 8 — questões | 0 — sair\nEscolha: ");if(scanf("%d",&q)!=1||q==0)break;if(!executar(q,0))puts("Não concluído; verifique os erros acima.");}return 0;
}
