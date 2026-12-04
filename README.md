# Atividade 03 — Grafos e municípios

Resolução das questões 1, 2, 3, 5, 6, 7 e 8 em C, utilizando a [biblioteca IBGE fornecida pelo professor](https://github.com/kennedyufersa/biblioteca_ibge).

## Compilação e execução (Linux)

```bash
make
./build/trabalho
```

Para executar uma questão diretamente, por exemplo a questão 1:

```bash
./build/trabalho 1
```

As consultas à biblioteca precisam de conexão com a internet quando os dados não estão em cache. Para executar a questão 8 com as coordenadas da tabela do enunciado:

```bash
./build/trabalho 8 --tabela
```

O mapa da questão 8 fica em `resultados/mapa_q8.html`.

Os resultados das questões que dependem da API ainda precisam ser validados, e o relatório final está pendente.
