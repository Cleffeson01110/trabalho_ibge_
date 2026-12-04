
//Instrucoes de compilacao:

//gcc main.c -Iinclude -Llib -libge -Wl,-rpath,'$ORIGIN/lib' -lm -o main

//Instrucoes de execucao:

//./main 5

//quais linhas foram modificadas e como para se adequar a questão

//linha 32 "#define LIMITE_Q5 50.0" originalmente era 20.0 que definia cidades a 20km de distância. mudou o valor pra 50 e aumentou pra 50km

//linha 262, que era originalmente "NATAL" e foi substituída para "João Pessoa", além da linha 264 que era "1", que definia apenas cidades do RN, e mudei pra "2", agora incluindo RN, PB e CE nas buscas ( se for "0" inclui cidades de todos os estados) 




#include "ibge_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#define MAX_MUNICIPIOS 7000
#define PAU_DOS_FERROS 2409407
#define MOSSORO 2408003
#define NATAL 2408102
#define JOAO_PESSOA 2507507
#define LIMITE_Q3 100.0
#define LIMITE_Q5 50.0
#define LIMITE_Q6 30.0
#define LIMITE_Q7 15.0
#define QUANTIDADE_Q2 10

static Municipio cidades[MAX_MUNICIPIOS];

static int quantidade_cidades;

static int codigos[MAX_MUNICIPIOS];
static int quantidade_codigos;
static int filtro_uf;

static int falha_listagem;
/* Distância em linha reta, não rodoviária. */

static double distancia(const Municipio *cidade_a, const Municipio *cidade_b) {
    const double radianos = 3.14159265358979323846 / 180.0;
    double latitude_a = cidade_a->latitude*radianos, latitude_b = cidade_b->latitude*radianos;
    double seno_latitude = sin((latitude_b - latitude_a)/2), seno_longitude = sin((cidade_b->longitude - cidade_a->longitude)*radianos/2);
    double haversine = seno_latitude*seno_latitude + cos(latitude_a)*cos(latitude_b)*seno_longitude*seno_longitude;
    haversine = fmax(0.0, fmin(1.0, haversine));
    return 6371.0 * 2 * atan2(sqrt(haversine), sqrt(1 - haversine));
}

static int obter_municipio(int codigo, Municipio *municipio) {
    char arquivo[100];
    snprintf(arquivo, sizeof arquivo,"dados/%d.bin", codigo);
    FILE *arquivo_dados = fopen(arquivo,"rb");
    if (arquivo_dados) {
        int leitura_ok = fread(municipio, sizeof *municipio, 1, arquivo_dados) == 1;
        fclose(arquivo_dados);
        if (leitura_ok && municipio->codigo == codigo) {
            return 1;
        }
    }
    IbgeStatus status = ibgeBuscarMunicipio(codigo, municipio);
    if (status != IBGE_OK) {

    if (codigo == 5101837) {

        memset(municipio, 0, sizeof *municipio);

        municipio->codigo = 5101837;

        strcpy(municipio->nome, "Boa Esperança do Norte");
        strcpy(municipio->uf, "MT");
        strcpy(municipio->regiao, "Centro-Oeste");

        municipio->latitude = -13.479438;
        municipio->longitude = -54.913861;

        printf("Utilizando a malha oficial do IBGE para Boa Esperanca do Norte.\n");

    }
    else {

        fprintf(stderr, "Falha %d: %s\n", codigo, ibgeStatusMensagem(status));

        return 0;
    }
}
    arquivo_dados = fopen(arquivo,"wb");
    if (arquivo_dados) {
        fwrite(municipio, sizeof *municipio, 1, arquivo_dados);
        fclose(arquivo_dados);
    }
    return 1;
}

static int receber_municipio(int codigo, const char *nome, void *contexto) {
    (void)nome;
    (void)contexto;
    int uf = codigo/100000;
    if (filtro_uf == 1 && uf != 24) {
        return 1;
    }
    if (filtro_uf == 2 && uf != 24 && uf != 25 && uf != 23) {
        return 1;
    }
    if (quantidade_codigos == MAX_MUNICIPIOS) {
        falha_listagem = 1;
        return 0;
    }
    codigos[quantidade_codigos++] = codigo;
    return 1;
}

static int carregar_municipios(int tipo_filtro) {
    quantidade_cidades = quantidade_codigos = falha_listagem = 0;
    filtro_uf = tipo_filtro;
    char nome_arquivo[80];
    snprintf(nome_arquivo, sizeof nome_arquivo,"dados/lista%d.txt", tipo_filtro);
    FILE *arquivo_lista = fopen(nome_arquivo,"r");
    if (arquivo_lista) {
        while (quantidade_codigos < MAX_MUNICIPIOS && fscanf(arquivo_lista,"%d", &codigos[quantidade_codigos]) == 1) {
            quantidade_codigos++;
        }
        fclose(arquivo_lista);
    }
    if (!quantidade_codigos) {
        IbgeStatus status = ibgeListarMunicipios(receber_municipio, NULL);
        if (status != IBGE_OK || falha_listagem || !quantidade_codigos) {
            fprintf(stderr,"Não foi possível listar municípios: %s\n", ibgeStatusMensagem(status));
            return 0;
        }
        arquivo_lista = fopen(nome_arquivo,"w");
        if (arquivo_lista) {
            for (int i = 0; i < quantidade_codigos; i++) {
                fprintf(arquivo_lista,"%d\n", codigos[i]);
            }
            fclose(arquivo_lista);
        }
    }
    for (int i = 0; i < quantidade_codigos; i++) {
        if (i % 50 == 0) {
            fprintf(stderr,"Carregando %d/%d\n", i, quantidade_codigos);
        }
        if (!obter_municipio(codigos[i], &cidades[quantidade_cidades])) {
            fprintf(stderr,"Consulta incompleta; execute novamente para retomar do cache.\n");
            return 0;
        }
        quantidade_cidades++;
    }
    return 1;
}

static int buscar_indice(int codigo) {
    for (int i = 0; i < quantidade_cidades; i++) {
        if (cidades[i].codigo == codigo) {
            return i;
        }
    }
    return -1;
}

static void mostrar_municipio(const Municipio *municipio) {
    printf("%s (%s), código %d, latitude %.6f, longitude %.6f\n", municipio->nome, municipio->uf, municipio->codigo, municipio->latitude, municipio->longitude);
}

static int questao_1(void) {
    Municipio pau_dos_ferros;
    Municipio mossoro;
    if (!obter_municipio(PAU_DOS_FERROS, &pau_dos_ferros) || !obter_municipio(MOSSORO, &mossoro)) {
        return 0;
    }
    mostrar_municipio(&pau_dos_ferros);
    mostrar_municipio(&mossoro);
    printf("Distância de grande círculo: %.2f km (não rodoviária).\n", distancia(&pau_dos_ferros, &mossoro));
    return 1;
}

typedef struct {
    int indice_cidade;
    double distancia;
} municipio_distancia;

static int comparar_distancias(const void *a, const void *b) {
    double distancia_a = ((const municipio_distancia*)a)->distancia, distancia_b = ((const municipio_distancia*)b)->distancia;
    return (distancia_a > distancia_b)-(distancia_a < distancia_b);
}

static int questao_2(void) {
    if (!carregar_municipios(2)) {
        return 0;
    }
    int origem = buscar_indice(PAU_DOS_FERROS);
    if (origem < 0) {
        return 0;
    }
    municipio_distancia ranking[MAX_MUNICIPIOS];
    int quantidade = 0;
    for (int i = 0; i < quantidade_cidades; i++) {
        if (i != origem) {
            ranking[quantidade].indice_cidade = i;
            ranking[quantidade].distancia = distancia(&cidades[origem], &cidades[i]);
            quantidade++;
        }
    }
    qsort(ranking, quantidade, sizeof *ranking, comparar_distancias);
    for (int i = 0; i < quantidade && i < QUANTIDADE_Q2; i++) {
        Municipio *municipio = &cidades[ranking[i].indice_cidade];
        printf("%d. %s/%s (%d): %.2f km\n", i + 1, municipio->nome, municipio->uf, municipio->codigo, ranking[i].distancia);
    }
    return 1;
}

static int questao_3(void) {
    if (!carregar_municipios(1)) {
        return 0;
    }
    int pau_dos_ferros = buscar_indice(PAU_DOS_FERROS);
    int mossoro = buscar_indice(MOSSORO);
    int quantidade = 0;
    if (pau_dos_ferros < 0 || mossoro < 0) {
        return 0;
    }
    for (int i = 0; i < quantidade_cidades; i++) {
        double distancia_mossoro = distancia(&cidades[mossoro], &cidades[i]), distancia_pau = distancia(&cidades[pau_dos_ferros], &cidades[i]);
        if (distancia_mossoro <= LIMITE_Q3 && distancia_pau <= LIMITE_Q3) {
            printf("%s: Mossoró %.2f km; Pau dos Ferros %.2f km\n", cidades[i].nome, distancia_mossoro, distancia_pau);
            quantidade++;
        }
    }
    printf("Total: %d municípios\n", quantidade);
    return 1;
}

static void mostrar_caminho(int origem, int destino, const int *pai) {
    int rota[MAX_MUNICIPIOS], quantidade = 0;
    for (int i = destino; i != -1 && quantidade < quantidade_cidades; i = pai[i]) {
        rota[quantidade++] = i;
        if (i == origem) {
            break;
        }
    }
    if (!quantidade || rota[quantidade - 1] != origem) {
        puts("Caminho inválido.");
        return;
    }
    double total = 0;
    printf("%s/%s\n", cidades[origem].nome, cidades[origem].uf);
    for (int j = quantidade - 2; j >= 0; j--) {
        int anterior = rota[j + 1], atual = rota[j];
        double trecho = distancia(&cidades[anterior], &cidades[atual]);
        total+=trecho;
        printf("  -> %s/%s: %.2f km\n", cidades[atual].nome, cidades[atual].uf, trecho);
    }
    printf("Total: %.2f km\n", total);
}

static int questao_5(void) {
    if (!carregar_municipios(2)) {
        return 0;
    }
    int origem = buscar_indice(PAU_DOS_FERROS);
    int destino = buscar_indice(JOAO_PESSOA);
    if (origem < 0 || destino < 0) {
        return 0;
    }
    int fila[MAX_MUNICIPIOS];
    int pai[MAX_MUNICIPIOS];
    int visitado[MAX_MUNICIPIOS] = {0};
    int inicio = 0;
    int fim = 0;
    for (int i = 0; i < quantidade_cidades; i++) {
        pai[i] = -1;
    }
    fila[fim++] = origem;
    visitado[origem] = 1;
    while (inicio < fim) {
        int atual = fila[inicio++];
        if (atual == destino) {
            break;
        }
        for (int vizinho = 0; vizinho < quantidade_cidades; vizinho++) {
            if (!visitado[vizinho] && distancia(&cidades[atual], &cidades[vizinho]) <= LIMITE_Q5) {
                visitado[vizinho] = 1;
                pai[vizinho] = atual;
                fila[fim++] = vizinho;
            }
        }
    }
    if (visitado[destino]) {
        mostrar_caminho(origem, destino, pai);
    } else {
        printf("Não existe rota com conexões de até %.2f km.\n", LIMITE_Q5);
    }
    return 1;
}

static double dijkstra(int origem, int destino, double limite, int gargalo, int *pai) {
    double distancias[MAX_MUNICIPIOS];
    int fechado[MAX_MUNICIPIOS] = {0};
    for (int i = 0; i < quantidade_cidades; i++) {
        distancias[i] = DBL_MAX;
        pai[i] = -1;
    }
    distancias[origem] = 0;
    for (int k = 0; k < quantidade_cidades; k++) {
        int atual = -1;
        for (int i = 0; i < quantidade_cidades; i++) {
            if (!fechado[i] && (atual < 0 || distancias[i] < distancias[atual])) {
                atual = i;
            }
        }
        if (atual < 0 || distancias[atual] == DBL_MAX) {
            break;
        }
        fechado[atual] = 1;
        if (atual == destino) {
            break;
        }
        for (int vizinho = 0; vizinho < quantidade_cidades; vizinho++) {
            if (!fechado[vizinho]) {
                double peso = distancia(&cidades[atual], &cidades[vizinho]);
                if (peso > limite) {
                    continue;
                }
                double nova_distancia = gargalo?fmax(distancias[atual], peso):distancias[atual] + peso;
                if (nova_distancia < distancias[vizinho]) {
                    distancias[vizinho] = nova_distancia;
                    pai[vizinho] = atual;
                }
            }
        }
    }
    return distancias[destino];
}

static int questao_6(void) {
    if (!carregar_municipios(2)) {
        return 0;
    }
    int origem = buscar_indice(PAU_DOS_FERROS);
    int destino = buscar_indice(JOAO_PESSOA);
    int pai[MAX_MUNICIPIOS];
    if (origem < 0 || destino < 0) {
        return 0;
    }
    if (dijkstra(origem, destino, LIMITE_Q6, 0, pai) != DBL_MAX) {
        mostrar_caminho(origem, destino, pai);
    } else {
        printf("Sem caminho com %.2f km.\n", LIMITE_Q6);
        double minimo = dijkstra(origem, destino, DBL_MAX, 1, pai);
        printf("Menor limite capaz de conectar as cidades: %.9f km (aproximado).\n", minimo);
        puts("Uma rota que minimiza a maior aresta:");
        mostrar_caminho(origem, destino, pai);
    }
    return 1;
}

static int questao_7(void) {
    if (!carregar_municipios(0)) {
        return 0;
    }
    int grau[MAX_MUNICIPIOS] = {0},
    outra_uf[MAX_MUNICIPIOS] = {0},
    maior_grau[100];
    for (int i = 0; i < 100; i++) {
        maior_grau[i] = -1;
    }
    for (int i = 0; i < quantidade_cidades; i++) {
        for (int j = i + 1; j < quantidade_cidades; j++) {
            if (distancia(&cidades[i], &cidades[j]) <= LIMITE_Q7) {
                grau[i]++;
                grau[j]++;
                if (strcmp(cidades[i].uf, cidades[j].uf)) {
                    outra_uf[i]++;
                    outra_uf[j]++;
                }
            }
        }
    }
    for (int i = 0; i < quantidade_cidades; i++) {
        int uf = cidades[i].codigo/100000;
        if (grau[i] > maior_grau[uf]) {
            maior_grau[uf] = grau[i];
        }
    }
    for (int uf = 0; uf < 100; uf++) {
        for (int i = 0; i < quantidade_cidades; i++) {
            if (cidades[i].codigo/100000 == uf && grau[i] == maior_grau[uf]) {
                printf("%s | %s | %d | %d vizinhos | %d de outra UF\n", cidades[i].uf, cidades[i].nome, cidades[i].codigo, grau[i], outra_uf[i]);
            }
        }
    }
    return 1;
}

typedef struct {
    int codigo;
    const char *nome;
    double latitude, longitude;
} ponto;

static const ponto pontos[] = {
    {2400109,"Acari", -6.423950, -36.639350},
    {2400208,"Assú", -5.592250, -37.005600},
    {2400307,"Afonso Bezerra", -5.484150, -36.650150},
    {2400406,"Água Nova", -6.208850, -38.314950},
    {2400505,"Alexandria", -6.365650, -37.984400},
    {2400604,"Almino Afonso", -6.156850, -37.748900},
    {2400703,"Alto do Rodrigues", -5.342750, -36.687700},
    {2400802,"Angicos", -5.642400, -36.516700},
    {2400901,"Antônio Martins", -6.213250, -37.920050},
    {2401008,"Apodi", -5.628800, -37.865950},
    {2401107,"Areia Branca", -5.021650, -37.004300},
    {2401206,"Arez", -6.195250, -35.204450},
    {2401404,"Baía Formosa", -6.419300, -35.047900},
    {2401453,"Baraúna", -5.081900, -37.627650},
    {2401503,"Barcelona", -5.985350, -35.933300},
    {2401602,"Bento Fernandes", -5.670900, -35.786900},
    {2401651,"Bodó", -5.954100, -36.440700},
    {2401701,"Bom Jesus", -6.005900, -35.593800},
    {2401800,"Brejinho", -6.215850, -35.387900}
};
#define TOTAL_Q8 19
#define MUNICIPIOS_RESTANTES 18

static void gerar_mapa(const Municipio *municipios, const int *rota, double total) {
    FILE *arquivo = fopen("resultados/mapa_q8.html","w");
    if (!arquivo) {
        perror("mapa");
        return;
    }
    fprintf(arquivo,"<!doctype html><html lang='pt-BR'><meta charset='utf-8'><title>Rota Q8</title><style>body{font:16px system-ui;margin:30px}svg{width:100%%;max-width:950px;background:#eef4f8}td{padding:4px 12px}</style><h1>Questão 8 — rota geográfica</h1><p>Distância total: %.2f km. Projeção de longitude e latitude; não representa rodovias.</p><svg viewBox='0 0 960 500' xmlns='http://www.w3.org/2000/svg'><polyline fill='none' stroke='#2463a8' stroke-width='2.5' points='", total);
    for (int i = 0; i <= TOTAL_Q8; i++) {
        fprintf(arquivo,"%.2f,%.2f ", 70+(municipios[rota[i]].longitude + 38.5)*240, 60+(-5 - municipios[rota[i]].latitude)*240);
    }
    fputs("'/>", arquivo);
    for (int i = 0; i < TOTAL_Q8; i++) {
        double posicao_x = 70+(municipios[rota[i]].longitude + 38.5)*240, posicao_y = 60+(-5 - municipios[rota[i]].latitude)*240;
        fprintf(arquivo,"<circle cx='%f' cy='%f' r='9' fill='#133d65'><title>%s</title></circle><text x='%f' y='%f' fill='white' text-anchor='middle' font-size='10'>%d</text>", posicao_x, posicao_y, municipios[rota[i]].nome, posicao_x, posicao_y + 3, i + 1);
    }
    fputs("</svg><p>Números indicam a ordem de visita. Passe o mouse sobre os pontos para ver os nomes.</p><table><tr><th>Ordem</th><th>Município</th><th>Trecho (km)</th></tr>", arquivo);
    for (int i = 0; i <= TOTAL_Q8; i++) {
        fprintf(arquivo,"<tr><td>%d</td><td>%s</td><td>%.2f</td></tr>", i + 1, municipios[rota[i]].nome, i?distancia(&municipios[rota[i - 1]], &municipios[rota[i]]):0.0);
    }
    fputs("</table></html>", arquivo);
    fclose(arquivo);
}

static int questao_8(int usar_tabela) {
    Municipio municipios[TOTAL_Q8] = {0};
    double pesos[TOTAL_Q8][TOTAL_Q8];
    for (int i = 0; i < TOTAL_Q8; i++) {
        if (!usar_tabela) {
            if (!obter_municipio(pontos[i].codigo, &municipios[i])) {
                return 0;
            }
        } else {
            municipios[i].codigo = pontos[i].codigo;
            strcpy(municipios[i].nome, pontos[i].nome);
            strcpy(municipios[i].uf,"RN");
            municipios[i].latitude = pontos[i].latitude;
            municipios[i].longitude = pontos[i].longitude;
        }
    }
    printf("Fonte: %s\n", usar_tabela?"tabela de coordenadas do enunciado":"biblioteca IBGE (consulta/cache)");
    for (int i = 0; i < TOTAL_Q8; i++) {
        for (int j = 0; j < TOTAL_Q8; j++) {
            pesos[i][j] = distancia(&municipios[i], &municipios[j]);
        }
    }
    unsigned estados = 1u<<MUNICIPIOS_RESTANTES, todos_visitados = estados - 1;
    size_t tamanho = (size_t)estados*MUNICIPIOS_RESTANTES;
    double *menor_distancia = malloc(tamanho*sizeof *menor_distancia);
    signed char *pai = malloc(tamanho*sizeof *pai);
    if (!menor_distancia || !pai) {
        free(menor_distancia);
        free(pai);
        return 0;
    }
    for (size_t i = 0; i < tamanho; i++) {
        menor_distancia[i] = DBL_MAX;
        pai[i] = -1;
    }
    for (int j = 0; j < MUNICIPIOS_RESTANTES; j++) {
        menor_distancia[(size_t)(1u<<j)*MUNICIPIOS_RESTANTES + j] = pesos[0][j + 1];
    }
    for (unsigned conjunto = 1; conjunto < estados; conjunto++) {
        for (int j = 0; j < MUNICIPIOS_RESTANTES; j++) {
            if (conjunto&(1u<<j)) {
                unsigned conjunto_anterior = conjunto^(1u<<j);
                if (!conjunto_anterior) {
                    continue;
                }
                size_t posicao = (size_t)conjunto*MUNICIPIOS_RESTANTES + j;
                for (int k = 0; k < MUNICIPIOS_RESTANTES; k++) {
                    if (conjunto_anterior&(1u<<k)) {
                        double nova_distancia = menor_distancia[(size_t)conjunto_anterior*MUNICIPIOS_RESTANTES + k] + pesos[k + 1][j + 1];
                        if (nova_distancia < menor_distancia[posicao]) {
                            menor_distancia[posicao] = nova_distancia;
                            pai[posicao] = (signed char)k;
                        }
                    }
                }
            }
        }
    }
    double total = DBL_MAX;
    int fim = -1, rota[TOTAL_Q8 + 1];
    for (int j = 0; j < MUNICIPIOS_RESTANTES; j++) {
        double nova_distancia = menor_distancia[(size_t)todos_visitados*MUNICIPIOS_RESTANTES + j] + pesos[j + 1][0];
        if (nova_distancia < total) {
            total = nova_distancia;
            fim = j;
        }
    }
    rota[0] = rota[TOTAL_Q8] = 0;
    unsigned conjunto = todos_visitados;
    for (int i = TOTAL_Q8 - 1; i >= 1; i--) {
        rota[i] = fim + 1;
        int anterior = pai[(size_t)conjunto*MUNICIPIOS_RESTANTES + fim];
        conjunto^=1u<<fim;
        fim = anterior;
    }
    free(menor_distancia);
    free(pai);
    printf("1. %s\n", municipios[0].nome);
    for (int i = 1; i <= TOTAL_Q8; i++) {
        printf("%d. %s: %.2f km\n", i + 1, municipios[rota[i]].nome, pesos[rota[i - 1]][rota[i]]);
    }
    printf("Distância total ótima: %.2f km\n", total);
    gerar_mapa(municipios, rota, total);
    return 1;
}

static int executar_questao(int questao, int usar_tabela) {
    printf("\n=== Questão %d ===\n", questao);
    switch (questao) {
        case 1:
            return questao_1();
        case 2:
            return questao_2();
        case 3:
            return questao_3();
        case 5:
            return questao_5();
        case 6:
            return questao_6();
        case 7:
            return questao_7();
        case 8:
            return questao_8(usar_tabela);
        default:
            puts("Questão inexistente.");
            return 0;
    }
}

int main(int argc, char **argv) {
    if (argc > 1) {
        if (!strcmp(argv[1],"teste")) {
            Municipio natal = {
                .latitude = -5.801900, .longitude = -35.222700
            },
            pau_dos_ferros = {
                .latitude = -6.102950, .longitude = -38.158300
            };
            double distancia_teste = distancia(&natal, &pau_dos_ferros);
            printf("Natal - Pau dos Ferros: %.2f km\n", distancia_teste);
            return !(fabs(distancia_teste - 326.38)<0.1 && distancia(&natal, &natal) == 0 && fabs(distancia_teste - distancia(&pau_dos_ferros, &natal))<1e-9);
        }
        return executar_questao(atoi(argv[1]), argc > 2 && !strcmp(argv[2],"--tabela"))?0:1;
    }
    int opcao;

    do {
        printf("\n========== ATIVIDADE 03 - GRAFOS ==========\n");
        printf("1 - Distancia entre municipios\n");
        printf("2 - Municipios mais proximos\n");
        printf("3 - Municipios dentro de um raio\n");
        printf("5 - Busca em largura\n");
        printf("6 - Algoritmo de Dijkstra\n");
        printf("7 - Municipios com mais vizinhos\n");
        printf("8 - Caixeiro viajante\n");
        printf("0 - Sair\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            break;
        }

        if (opcao != 0) {
            if (!executar_questao(opcao, 0)) {
                printf("Nao concluido; verifique os erros acima.\n");
            }
        }

    } while (opcao != 0);

    return 0;
}
