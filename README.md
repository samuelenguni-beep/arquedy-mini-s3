# Arquedy Mini S3

**[Arquedy Vida — uso, gestos, personalidade, regras e instalação na VPS](VIDA.md)**

Pet virtual de mesa para a **LCDWIKI ES3C28P com ESP32-S3 e tela capacitiva de 2,8″**. O rosto reage aos carinhos, o LED acompanha a cor dos olhos e o alto-falante emite sons de interação e alertas. O pet, as ferramentas de rotina e os dez jogos funcionam sem internet.

**[Baixar o código do S3](https://github.com/samuelenguni-beep/arquedy-mini-s3/archive/refs/heads/main.zip)** · [Instalação e pinagem](TOUCH-S3.md) · [Todos os comandos](FUNCOES.md) · [Rede e backup](LEIA-ME.md) · [API opcional](api/README.md) · [Desenvolvimento](DESENVOLVIMENTO.md)

Este repositório é dedicado ao **S3 com touch**. Para a placa de 1,44″ com botões, use o [Arquedy Mini C3](https://github.com/samuelenguni-beep/arquedy-mini).

**Ações por contexto** — O cronômetro mostra Iniciar, Pausar e Retomar conforme a contagem. Nos acessórios, Comprar muda para Equipar quando o item já pertence ao pet.

O quadro central ocupa 240 × 240 pixels. A barra lateral de 80 pixels fica à direita. O menu, a central e os ajustes de tela usam a largura inteira.

## Hibernação automática

Todos os dias às 23h, inclusive nos fins de semana, o aparelho salva o estado e entra em sono profundo até as 5h da manhã seguinte, no horário de Brasília. A regra funciona em Mesa e Portátil. Se o relógio ficar válido durante a madrugada, o aparelho calcula apenas o tempo restante. Sem data válida, continua ligado. Para mudar a agenda, edite a tabela `nights` em `ArquedyMini/Night.h` antes de compilar.

A rotina aguarda um minuto sem interação e respeita jogos em andamento, contadores ativos, alertas, pareamento com PIN e operações de rede em andamento. Um alarme habilitado ou tarefa prevista até as 5h mantém a placa acordada até o atendimento. Com menos de um minuto restante, o aparelho fica acordado. A hibernação manual mantém os tempos anteriores e pode atravessar alertas.

Apagar a tela só desliga a iluminação e reduz o trabalho de desenho. No sono profundo, o programa fica suspenso até o temporizador ou um toque na tela despertar a placa; um toque de madrugada acorda, e depois de um minuto parado ela volta a dormir até as 5h. O horário pode variar com a precisão do relógio interno e a duração da inicialização.

## Primeira gravação

1. Extraia o ZIP em uma pasta nova. Se estiver atualizando a placa, exporte antes o backup pelo painel. Guarde seu arquivo local de configuração.
2. Instale **esp32 by Espressif Systems 3.3.10**, **NimBLE-Arduino 2.6.0**, **Adafruit GFX Library**, **Adafruit BusIO** e **Adafruit ILI9341**. O touch usa Wire diretamente. ESP_I2S já acompanha o pacote ESP32.
3. Para usar Wi-Fi, copie [Private.h.example](ArquedyMini/Private.h.example) para `ArquedyMini/Private.h`. Preencha `ARQ_SSID` e `ARQ_PASSWORD` localmente. Se já usa esse arquivo na versão testada, pode reaproveitá-lo.
4. Abra [ArquedyMini.ino](ArquedyMini/ArquedyMini.ino) no Arduino IDE. Selecione **ESP32S3 Dev Module**, **USB Mode → Hardware CDC and JTAG**, **Huge APP (3MB No OTA)**, a capacidade real da flash e a porta USB. Verifique e grave.
5. Na inicialização, confira as faixas vermelha, verde, azul, branca e preta e a indicação **Touch 0x38 OK**. Toque no rosto para testar o carinho. Abra MENU → Tela para ajustar o brilho e o som local. O microfone está desativado.

## Navegação

| Na tela inicial | O que fazer |
|---|---|
| PET | Toque no rosto para fazer carinho. Acompanhe o nível, o XP e as expressões |
| FOCO | Toque na aba para ver a contagem. Abra **Foco** na barra lateral e toque em **Iniciar** |
| STATUS | Veja a meta diária. Toque em **Status** para consultar a produtividade e os dados do pet |
| MENU | Toque para abrir a grade em tela cheia. Deslize ou use as setas para trocar de página |
| Barra lateral | Os comandos de cima mudam conforme a tela. **Início** volta ao rosto e **Cores** abre a paleta |

Deslize o dedo na horizontal para trocar de aba. Segure o rosto por 1 segundo para o relógio ou por 3 segundos para Energia. Solte para confirmar. Nos jogos, toque no lado indicado ou no comando correspondente da barra lateral.

Nos alarmes, escolha **Editar**, ajuste a hora com **+1 h**, toque em **Minutos**, use **+1 min** e confirme em **Salvar**.

## Central e agenda

No rosto, deslize do topo para baixo para ver a fila, as prioridades e o último aviso do iPhone, quando habilitado. **Feitas** mostra as últimas dez conclusões. **Ajustes** abre os controles deslizantes de brilho e som e os temas Oceano, Orquídea e Floresta. Os jogos e o rosto preservam o desenho e a faixa lateral.

Cadastre tarefas em **Painel → Rotina**. A placa mantém 12 tarefas, repetições semanais, antecedência e histórico curto na memória não volátil. Para cadastro de fora da rede local e histórico ampliado, veja [Agenda na VPS](api/AGENDA.md). É opcional. O pet inicia sem esperar a rede. Após um corte total de alimentação, confira o relógio antes de confiar nos horários.

## Funções

- **Pet** — 28 expressões, humor, nível, acessórios, coleção, missões, diário, conquistas e histórico semanal.
- **Tarefas** — em Painel → Rotina, agende até doze avisos com data, hora e melodia. Consulte em MENU → Tarefas. No aviso, **Adiar** dá mais cinco minutos e **Feito** conclui.
- **Organização** — foco com pausas, produtividade, cronômetro com voltas, treino, descanso, temporizador, hidratação e três alarmes.
- **Jogos** — reflexo, memória, desvio, pedra-papel-tesoura, pesca, equilíbrio, corrida, conta rápida, par ou ímpar e maior número. Veja as [regras e comandos](FUNCOES.md#jogos).
- **Bluetooth** — controle de mídia no iPhone, informações da faixa, perfis HID, AMS e avisos opcionais ANCS. Volume atua no telefone. O som do S3 é ajustado em Tela e som.
- **Energia** — em MENU → Tela e som, arraste o brilho entre 10 e 100% e selecione 30, 60, 120 ou 300 s para apagar. Com o automático ligado, 8 s antes do prazo o brilho desce suavemente até cerca de 25% em 5 s e apaga nos 3 s seguintes. Ao acordar, sobe de 0 ao brilho escolhido em 10 s; um toque no meio da descida volta a subir dali. O relógio aparece no rosto aos 3 minutos. Configurações anteriores são preservadas. O primeiro toque só desperta. Em Energia, segure o segundo controle por 1 segundo para ligar ou desligar o automático da tela. O segundo controle troca o modo: Mesa → Portátil → Automático (Portátil na bateria, Mesa na tomada). Com a tela apagada a CPU cai para 80 MHz e o controlador da tela dorme; no modo Portátil, sem Wi-Fi nem Bluetooth, ela cochila entre as leituras do toque. A hibernação manual acorda no tempo escolhido, 90 s antes do próximo alarme ou tarefa, ou com um toque, e os contadores seguem contando. **Desligar** põe a placa em sono profundo até você conectar o cabo USB (ou apertar RESET).
- **Bateria** — lida no GPIO 9 (divisor 2:1). O ícone no topo mostra a carga (ciano na tomada, dourado fraca, rosa no fim) e Sistema mostra tensão, carga e autonomia estimada. A placa não informa se o USB está ligado: tomada é deduzida pela tensão, e USB sem bateria aparece como tomada. A proteção fica desligada por padrão, porque o terminal BAT pode mostrar tensão sem célula e uma leitura baixa faria a placa hibernar ao ligar. Depois de conferir a tensão em Sistema com a bateria conectada, defina `ARQ_BATTERY_GUARD 1` no Private.h: com a bateria fraca (~3,6 V) o pet fica com sono, aparece um aviso e a atualização pelo painel fica bloqueada; no nível crítico (~3,45 V) grava tudo e hiberna 30 min. Calibre com `ARQ_BATTERY_DIVISOR` no Private.h se a tensão divergir do multímetro.
- **Arquedy Fit** — em MENU → Sistema e Ritmo, **Ritmo** mostra o vínculo e o painel e **Treino Ritmo** a ficha da sessão aberta no Ritmo, com fila offline. Exige a API na VPS. Veja [instalação e uso](FIT.md). A hibernação manual pausa os contadores e usa um tempo programado para acordar.
- **Rede** — relógio por NTP, clima, próximos jogos e resultados do São Paulo FC e destaques do g1. A temperatura fica em traços até haver uma leitura recente.

## Wi-Fi, painel e VPS

Use uma rede de 2,4 GHz. O arquivo Private.h tem prioridade sobre os campos de [Config.h](ArquedyMini/Config.h). Um SSID preenchido no firmware prevalece sobre a rede salva pelo painel. Opcionalmente, defina `ARQ_SSID2` e `ARQ_PASSWORD2`: se a rede atual não conectar em 15 s, o S3 tenta a outra, alternando; a rede salva pelo painel fica como última reserva. Sem nenhuma rede configurada, abra **MENU → Painel WiFi**, conecte-se a **Arquedy-Config** e use o IP e os códigos exibidos. A rede temporária dura dez minutos.

Na rede local, acesse pelo navegador o endereço HTTP indicado em Painel. O código de acesso de dez dígitos muda ao reiniciar. Use o painel para personalizar o pet, revisar o histórico e exportar o backup. Mantenha o painel em uma rede de confiança.

Para reutilizar a VPS, habilite `ARQ_API_URL` e `ARQ_API_TOKEN` no Private.h. Informe a URL HTTPS completa de `/v1/resumo` e o token sem o prefixo Bearer. Sem essas definições, o S3 consulta as fontes diretamente. Consulte o [guia da VPS](api/README.md) para instalação, cache e diagnóstico.

**Não publique** o Private.h, backups, tokens, credenciais, fotos de códigos de pareamento ou binários personalizados.

## Expressões

![Galeria das 28 expressões desenhadas pelo firmware](ArquedyMini/Expressoes.png)

## Validação

O responsável pelo projeto confirmou o teste físico do firmware de origem. O [GitHub Actions](https://github.com/samuelenguni-beep/arquedy-mini-s3/actions/workflows/mini-s3.yml) executa testes e compila as variantes direta e VPS. Para investigar falhas, consulte o [diagnóstico do S3](TOUCH-S3.md#diagnóstico-rápido).
