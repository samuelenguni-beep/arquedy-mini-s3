# Arquedy Mini S3

Pet virtual de mesa para a **LCDWIKI ES3C28P com ESP32-S3 e tela capacitiva de 2,8″**. O rosto reage aos carinhos, o LED acompanha a cor dos olhos e o alto-falante emite sons de inicialização, interação e alertas. O pet, as ferramentas de rotina e os oito jogos funcionam sem internet.

**[Baixar o código do S3](https://github.com/samuelenguni-beep/arquedy-mini-s3/archive/refs/heads/main.zip)** · [Instalação e pinagem](TOUCH-S3.md) · [Todos os comandos](FUNCOES.md) · [Rede e backup](LEIA-ME.md) · [API opcional](api/README.md) · [Desenvolvimento](DESENVOLVIMENTO.md)

Este repositório é dedicado ao **S3 com touch**. Para a placa de 1,44″ com botões, use o [Arquedy Mini C3](https://github.com/samuelenguni-beep/arquedy-mini).

![Simulação do conteúdo das abas PET, FOCO, STATUS e MENU, do clima e do modo noturno](ArquedyMini/Abas.png)

As prévias mostram o quadro central com dados de exemplo. Na placa, a tela horizontal de 320 × 240 exibe esse quadro em 240 × 240 e uma barra de controles à direita.

## Primeira gravação

1. Extraia o ZIP em uma pasta nova. Se estiver atualizando a placa, exporte antes o backup pelo painel. Guarde seu arquivo local de configuração.
2. Instale **esp32 by Espressif Systems 3.3.10**, **NimBLE-Arduino 2.6.0**, **Adafruit GFX Library**, **Adafruit BusIO** e **Adafruit ILI9341**. O touch usa Wire diretamente. ESP_I2S já acompanha o pacote ESP32.
3. Para usar Wi-Fi, copie [Private.h.example](ArquedyMini/Private.h.example) para `ArquedyMini/Private.h`. Preencha `ARQ_SSID` e `ARQ_PASSWORD` localmente. Se já usa esse arquivo na versão testada, pode reaproveitá-lo.
4. Abra [ArquedyMini.ino](ArquedyMini/ArquedyMini.ino) no Arduino IDE. Selecione **ESP32S3 Dev Module**, **USB Mode → Hardware CDC and JTAG**, **Huge APP (3MB No OTA)**, a capacidade real da flash e a porta USB. Verifique e grave.
5. Na inicialização, confira as faixas vermelha, verde, azul, branca e preta e a indicação **Touch 0x38 OK**. Toque no rosto para testar o carinho. Abra MENU e toque em Sistema para conferir o nível do microfone.

## Navegação

| Na tela inicial | O que fazer |
|---|---|
| PET | Toque no rosto para fazer carinho. Acompanhe o nível, o XP e as expressões |
| FOCO | Toque na aba para ver a contagem. Toque em Abrir e depois em B para iniciar ou pausar |
| STATUS | Veja a meta diária. Toque em Abrir para consultar produtividade e dados do pet |
| MENU | Toque para abrir a lista, deslize para cima ou para baixo e escolha uma das cinco linhas |
| Barra lateral | Use os dois primeiros controles como A e B. Início volta ao rosto e Cores abre a paleta |

Deslize o dedo na horizontal para trocar de aba. Segure o rosto por 1 segundo para o relógio ou por 3 segundos para Energia. Solte para confirmar. Nos jogos, toque na metade esquerda para A e na direita para B.

![Exemplos das telas de rotina e progresso](ArquedyMini/Telas.png)

## Funções

- **Pet** — 28 expressões, humor, nível, acessórios, coleção, missões, diário, conquistas e histórico semanal.
- **Tarefas** — em Painel → Rotina, agende até oito avisos com data, hora e melodia. Consulte em MENU → Tarefas. No aviso, A adia cinco minutos e B conclui.
- **Organização** — foco com pausas, produtividade, cronômetro com voltas, treino, descanso, temporizador, hidratação e três alarmes.
- **Jogos** — reflexo, memória, desvio, pedra-papel-tesoura, pesca, equilíbrio, corrida e conta rápida. Veja as [regras e comandos](FUNCOES.md#jogos).
- **Bluetooth** — controle de mídia no iPhone, informações da faixa, perfis HID, AMS e avisos opcionais ANCS. Volume atua no telefone. Os efeitos locais têm volume fixo.
- **Energia** — em MENU → Tela, A seleciona o campo e B muda o brilho (10 a 100%) ou o tempo para apagar (30, 60, 120 ou 300 s). Por padrão, o brilho cai para metade após 1 minuto sem toque. Após 2 minutos, a luz de fundo e o RGB apagam. O primeiro toque só desperta. Em Energia, segure B por 1 segundo para alternar esse recurso. A hibernação manual pausa os contadores e usa um tempo programado para acordar.
- **Rede** — relógio por NTP, clima, próximos jogos e resultados do São Paulo FC e destaques do g1. A temperatura fica em traços até haver uma leitura recente.

## Wi-Fi, painel e VPS

Use uma rede de 2,4 GHz. O arquivo Private.h tem prioridade sobre os campos de [Config.h](ArquedyMini/Config.h). Um SSID preenchido no firmware prevalece sobre a rede salva pelo painel. Sem nenhuma rede configurada, abra **MENU → Painel**, conecte-se a **Arquedy-Config** e use o IP e os códigos exibidos. A rede temporária dura dez minutos.

Na rede local, acesse pelo navegador o endereço HTTP indicado em Painel. O código de acesso de dez dígitos muda ao reiniciar. Use o painel para personalizar o pet, revisar o histórico e exportar o backup. Mantenha o painel em uma rede de confiança.

Para reutilizar a VPS, habilite `ARQ_API_URL` e `ARQ_API_TOKEN` no Private.h. Informe a URL HTTPS completa de `/v1/resumo` e o token sem o prefixo Bearer. Sem essas definições, o S3 consulta as fontes diretamente. Consulte o [guia da VPS](api/README.md) para instalação, cache e diagnóstico.

**Não publique** o Private.h, backups, tokens, credenciais, fotos de códigos de pareamento ou binários personalizados.

## Expressões

![Galeria das 28 expressões desenhadas pelo firmware](ArquedyMini/Expressoes.png)

## Validação

O responsável pelo projeto confirmou o teste físico do firmware de origem. O [GitHub Actions](https://github.com/samuelenguni-beep/arquedy-mini-s3/actions/workflows/mini-s3.yml) executa testes e compila as variantes direta e VPS. Para investigar falhas, consulte o [diagnóstico do S3](TOUCH-S3.md#diagnóstico-rápido).
