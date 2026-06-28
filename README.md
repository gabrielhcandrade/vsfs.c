# 📁 Micro Sistema de Arquivos (vsfs) - Projeto 1

Este projeto é uma implementação didática de um **Very Simple File System (vsfs)** desenvolvida em **C**. O objetivo é simular as estruturas fundamentais de um sistema de arquivos utilizando um único arquivo binário (`disco.img`) como abstração de um disco físico.

---

# 🏗️ Arquitetura do Sistema

O disco virtual possui blocos de **4 KB (4096 bytes)** e é dividido nas seguintes regiões:

1. **Superbloco**
   - Armazena os metadados do sistema:
     - Número mágico
     - Quantidade de inodes
     - Quantidade de blocos de dados
     - Offsets das regiões do disco

2. **Bitmap de Inodes**
   - Controla quais inodes estão livres (`0`) ou ocupados (`1`).

3. **Bitmap de Dados**
   - Controla quais blocos de dados estão livres (`0`) ou ocupados (`1`).

4. **Tabela de Inodes**
   - Contém todos os inodes do sistema.
   - Cada inode armazena:
     - Tipo do arquivo
     - Tamanho
     - Ponteiros diretos para os blocos de dados.

5. **Região de Dados**
   - Local onde os dados dos arquivos são efetivamente armazenados.

---

# 🚀 Como Compilar

### Linux / Windows (GCC)

```bash
gcc -Wall -o vsfs vsfs.c
```

---

# ▶️ Como Executar

### Windows (PowerShell)

```powershell
.\vsfs.exe
```

### Linux

```bash
./vsfs
```

O programa executa automaticamente as seguintes etapas:

1. Formata o disco virtual (`mkfs`);
2. Cria um arquivo de teste;
3. Grava o arquivo no disco;
4. Lê o arquivo gravado e exibe seu conteúdo.

---

# 💾 Verificando a Persistência

O projeto implementa as operações fundamentais de um sistema de arquivos:

- Formatação (`mkfs`)
- Escrita (`write`)
- Leitura (`read`)

A persistência pode ser verificada de duas formas.

---

## 1. Leitura pelo próprio sistema

A função `read_file(inum)` recupera o conteúdo armazenado no disco virtual e o imprime no terminal.

### Saída esperada

```text
[MKFS] Disco formatado.
[WRITE] Arquivo gravado no Inode 0 (61 bytes).

[READ] Conteudo do arquivo:
Testando a persistencia de um bloco de dados no nosso vsfs!
```

---

## 2. Inspeção direta do arquivo binário

Após a execução, será criado o arquivo:

```text
disco.img
```

Esse arquivo representa o disco virtual do sistema de arquivos.

Seu tamanho será de aproximadamente:

```text
262 KB
```

(64 blocos de 4 KB + estruturas de metadados)

### Windows (PowerShell)

Procure pela string gravada:

```powershell
Select-String -Path .\disco.img -Pattern "Testando"
```

> **Observação:** Como `disco.img` é um arquivo binário, a saída pode conter linhas em branco devido aos bytes nulos.

### Linux

```bash
strings disco.img
```

### Saída esperada

```text
Testando a persistencia de um bloco de dados no nosso vsfs!
```

---

# 📂 Estrutura do Projeto

```text
.
├── vsfs.c          # Código-fonte principal
├── disco.img       # Disco virtual gerado em tempo de execução
└── README.md
```

---

# 🛠️ Funcionalidades Implementadas

- ✅ Formatação do disco virtual (`mkfs`)
- ✅ Criação do superbloco
- ✅ Inicialização dos bitmaps
- ✅ Alocação de inodes
- ✅ Alocação de blocos de dados
- ✅ Escrita de arquivos
- ✅ Leitura de arquivos
- ✅ Persistência dos dados em `disco.img`

---

# 📚 Objetivo

Este projeto foi desenvolvido com fins didáticos para demonstrar, de forma simplificada, o funcionamento interno de um sistema de arquivos, incluindo:

- gerenciamento de metadados;
- alocação de blocos;
- persistência em disco;
- organização dos dados utilizando inodes e bitmaps.
