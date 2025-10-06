# Desafio Técnico – Desenvolvedor Backend C Embarcado

Este projeto implementa uma solução em C para simular um terminal POS (Point of Sale), focando em transações financeiras, processamento seguro e protocolos do setor de meios de pagamento.

## Conteúdo do Projeto

- `include/`: Arquivos de cabeçalho (.h) para os módulos.
- `src/`: Arquivos de implementação (.c) para os módulos.
- `cli/`: Aplicação de linha de comando (CLI) para demonstração e testes.
- `tests/`: (Neste projeto, os testes unitários estão integrados ao CLI para simplicidade).
- `docs/`: Documentação adicional, como o diagrama da Máquina de Estados.
- `Makefile`: Para compilação e execução do projeto.

## Módulos Implementados

### 1. Algoritmo de Luhn (`luhn.h`, `luhn.c`)

Implementa a função `luhn_validate(const char *pan)` para validar números de cartão (PAN) usando o algoritmo de Luhn. Possui cobertura de testes para números válidos e inválidos.

### 2. ISO 8583 (`iso8583.h`, `iso8583.c`)

Biblioteca para montar e interpretar mensagens ISO 8583 (MTI 0200 e 0210) para vendas. Suporta os seguintes campos relevantes:

- **MTI**: Message Type Indicator (e.g., "0200", "0210")
- **Field 2**: PAN (Primary Account Number) - LLVAR
- **Field 3**: Processing Code
- **Field 4**: Amount, Transaction
- **Field 7**: Transmission Date & Time
- **Field 11**: System Trace Audit Number (STAN)
- **Field 12**: Local Transaction Time
- **Field 37**: Retrieval Reference Number (RRN)
- **Field 41**: Card Acceptor Terminal ID
- **Field 49**: Currency Code, Transaction
- **Field 128**: Private Data (exemplo de campo LLLVAR)

Utiliza buffers estáticos (até 512 bytes) e implementa a geração e interpretação de bitmap.

### 3. Máquina de Estados (FSM) (`fsm.h`, `fsm.c`)

Implementa uma máquina de estados para o fluxo de uma transação POS com os seguintes estados e transições:

- **Estados**: `IDLE`, `CARD`, `ISO_SEND`, `WAIT_RESP`, `APPROVED`, `DECLINED`.
- **Fluxo**: `IDLE` → `CARD` → `ISO_SEND` → `WAIT_RESP` → `{APPROVED | DECLINED}`.
- **Reverso automático**: Em caso de `TIMEOUT` no estado `WAIT_RESP`, a transação retorna para `IDLE`.

### 4. Persistência Segura (`secure_storage.h`, `secure_storage.c`)

Simula uma memória flash (array fixo de 4 KB) para gravar logs de transações. As características incluem:

- **Mascaramento de PAN**: O PAN é mascarado (`123456******3456`) antes de ser armazenado.
- **Cifragem simples**: Os logs são cifrados via XOR simples para simulação de segurança.
- **Leitura e listagem**: Funções para ler logs específicos e listar todos os logs decifrados.

## Como Compilar e Executar

### Pré-requisitos

- `gcc` (compilador C)
- `make`

### Compilação

Para compilar o projeto, execute:

```bash
make build
```

Isso criará o executável `cli/pos_terminal`.

### Execução de Testes Automatizados

O CLI inclui um modo de teste que executa testes unitários para Luhn, ISO 8583, FSM e Secure Storage. Para executá-los:

```bash
make test
```

Ou diretamente:

```bash
./cli/pos_terminal test
```

### Modo Demonstração (Venda Simulada)

Para simular uma venda, você precisa fornecer um PAN (número de cartão) e um valor. O PAN será validado pelo algoritmo de Luhn. Exemplo:

```bash
make demo PAN=49927398716 AMOUNT=000000010000
```

Ou diretamente:

```bash
./cli/pos_terminal demo 49927398716 000000010000
```

Substitua `49927398716` pelo PAN desejado e `000000010000` pelo valor (ex: 100.00).

### Listar e Decifrar Logs Persistidos

Para visualizar os logs de transações armazenados na memória flash simulada (com PAN mascarado e decifrados):

```bash
make list_logs
```

Ou diretamente:

```bash
./cli/pos_terminal list_logs
```

### Limpeza

Para remover os arquivos de build:

```bash
make clean
```

## Arquitetura e Decisões Técnicas

- **Modularidade**: O código é dividido em módulos (`luhn`, `iso8583`, `fsm`, `secure_storage`) com arquivos de cabeçalho e implementação separados para facilitar a manutenção e testabilidade.
- **C99 e Autônomo**: O projeto é escrito em C99, sem dependências externas, conforme solicitado. O `Makefile` gerencia a compilação.
- **Buffers Estáticos**: Para ISO 8583, foram utilizados buffers estáticos de 512 bytes para simular um ambiente embarcado com recursos limitados.
- **Simulação de Flash**: A memória flash é simulada por um array `uint8_t` de 4KB. A persistência é volátil (não sobrevive à reinicialização do programa), mas demonstra o conceito de escrita e leitura de blocos.
- **Segurança (Simulada)**: O mascaramento de PAN é feito antes da escrita na 

memória flash, e a cifragem XOR é aplicada para simular a proteção dos dados em trânsito/armazenamento. Em um ambiente real, seriam usadas técnicas criptográficas mais robustas.
- **CLI Unificado**: O aplicativo de linha de comando (`cli/main.c`) serve tanto para demonstração quanto para execução de testes automatizados, simplificando a interface.

## Diagrama da Máquina de Estados (FSM)

O diagrama da Máquina de Estados (FSM) está disponível em `docs/fsm_diagram.png`.

![Diagrama FSM](docs/fsm_diagram.png)



## Compilação para ARMCortex-M (Cross-toolchain simulado)

Embora o `Makefile` atual compile para `Linux x86_64`, a estrutura do código é projetada para ser compatível com ambientes embarcados. Para compilar para `ARMCortex-M`, seria necessário configurar um `cross-toolchain` apropriado e ajustar as variáveis `CC` e `CFLAGS` no `Makefile` para usar o compilador ARM GCC (e.g., `arm-none-eabi-gcc`). O código em si não possui dependências de sistema operacional, tornando-o portátil.

```makefile
# Exemplo de configuração para cross-compilação (não ativo por padrão)
# ARM_CC = arm-none-eabi-gcc
# ARM_CFLAGS = -Wall -Wextra -std=c99 -Iinclude -mcpu=cortex-m4 -mthumb -specs=nosys.specs
#
# arm_build: $(OBJS) $(CLI_OBJ)
#	$(ARM_CC) $(ARM_CFLAGS) $^ -o $@ $(ARM_LDFLAGS)
```

