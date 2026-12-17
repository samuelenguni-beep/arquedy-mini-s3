# Arquedy Mini • LCDWIKI ESP32-S3 de 2,8″

Use a versão com FT6336G capacitivo. A seleção do ESP32-S3 ativa este conjunto de pinos automaticamente. O modelo ES3N28P sem digitalizador capacitivo não oferece os comandos necessários.

## Instalação pelo Arduino IDE

1. Baixe o [ZIP desta versão](https://github.com/samuelenguni-beep/arquedy-mini-s3/archive/refs/heads/main.zip), extraia e abra **ArquedyMini/ArquedyMini.ino**.
2. Instale **esp32 by Espressif Systems 3.3.10**, **NimBLE-Arduino 2.6.0**, **Adafruit GFX Library**, **Adafruit BusIO** e **Adafruit ILI9341**. O áudio usa ESP_I2S do pacote ESP32.
3. Selecione **ESP32S3 Dev Module**, **Huge APP (3MB No OTA)**, **Hardware CDC and JTAG** e o tamanho de flash da placa. Use a porta USB da placa. Essa partição não permite atualização OTA.
4. Antes de gravar, configure a rede conforme abaixo.

## Wi-Fi e VPS

O caminho recomendado é copiar [Private.h.example](ArquedyMini/Private.h.example) para **ArquedyMini/Private.h** e editar a cópia na IDE. Esse arquivo fica fora do Git. Se preferir preencher a configuração diretamente, use a alternativa abaixo.

Abra a aba **Config.h** na IDE e preencha as aspas de `ARQ_SSID` e `ARQ_PASSWORD` com uma rede de 2,4 GHz. Grave o sketch por USB. O ícone Wi-Fi aparece na barra superior e **Menu → Painel** mostra o IP quando conectado.

Se já tiver o **Private.h** do C3, copie-o para a pasta do sketch antes de abrir a IDE. Nesse caso edite apenas o Private.h, que substitui o bloco de credenciais do Config.h. Também é possível fazer uma cópia de **Private.h.example** com esse nome. Guarde os dados apenas localmente. Não publique o Config.h preenchido nem o binário personalizado.

Com SSID preenchido, o S3 usa a rede definida no código. Com SSID vazio, usa a rede salva no painel ou abre Arquedy-Config se não houver rede salva. Na reconexão de um telefone já pareado, o Bluetooth pode iniciar primeiro.

Para usar a VPS, habilite também `ARQ_API_URL` e `ARQ_API_TOKEN` no mesmo arquivo, com a URL HTTPS completa terminando em `/v1/resumo` e o token sem o prefixo Bearer. Sem essas definições o firmware faz as consultas diretas de clima, futebol e notícias. A temperatura pode mostrar traços até a primeira atualização.

## Controles

O desenho ocupa 240 × 240 pixels. Na faixa de 80 pixels à direita ficam, de cima para baixo, A, B, Início e Cores. Os dois primeiros mostram nomes de ações no rosto, no menu, nas confirmações e nos avisos. Os comandos são executados ao soltar.

| Onde | Gesto | Ação |
|---|---|---|
| Aba PET | Toque no rosto ou em Afeto | Carinho |
| Rosto | Segure o rosto por 1 s / 3 s | Relógio / Energia |
| Tela inicial | Toque em PET, FOCO ou STATUS | Mostra o resumo da aba. Toque no quadro ou em Abrir para entrar em Foco ou Status |
| Tela inicial | Deslize na horizontal ou toque em Abas | Alterna entre as quatro abas |
| Tela inicial | Toque em MENU | Abre a lista |
| Menu | Deslize para cima ou para baixo | Próxima opção ou anterior |
| Menu | Toque em uma das cinco linhas | Abre a opção tocada |
| Jogos e demais telas | Metade esquerda / direita do quadro | A / B, inclusive comandos longos |
| Barra lateral | Início / Cores | Voltar ao rosto / abrir a paleta |
| Energia | Segure B por 1 s e solte antes de 3 s | Ativa ou desativa o brilho automático e salva a preferência |
| Sistema | Observe Mic e fale perto da placa | Mostra o pico local da entrada, sem gravar arquivos nem enviar áudio |
| Inicialização | Mantenha o dedo na segunda área lateral (B) durante a inicialização do touch | Atalho de Bluetooth sem Wi-Fi |

Para as demais funções, use a tabela A/B do [guia de funções](FUNCOES.md). Confirmar e dispensar alertas têm prioridade. A tela Volume controla o iPhone. Os sons locais têm volume fixo.

## Agenda de tarefas

1. Entre no painel pelo navegador com o código do S3 e abra **Rotina → Tarefas**. Confira o relógio do pet. Se estiver sem internet, ajuste em **Relógio local**. Use horário de Brasília (UTC−3).
2. Digite até 40 caracteres, escolha data, hora futura e aviso **Florir**, **Gotas** ou **Silencioso**. Toque em **Agendar tarefa**. A tela usa texto sem acentos. Para corrigir um item, exclua e cadastre novamente.
3. No S3, abra **MENU → Tarefas**. A percorre a fila em ordem de horário e B permite ouvir o som escolhido. No aviso, A adia cinco minutos e B conclui e remove a tarefa. Atualize o painel para ver as mudanças feitas no dispositivo.

São até oito tarefas de ocorrência única. A tela acende e a melodia toca uma vez, salvo no modo silencioso. O aviso fica pendente mesmo se a tela apagar de novo. Avisos simultâneos aparecem em sequência, com prioridade para pareamento e alarmes do sistema. A agenda funciona offline com o relógio ajustado. Na hibernação manual não há aviso sonoro nem despertar por tarefa. Pendências vencidas aparecem quando o S3 volta a funcionar com hora válida.

A agenda e os ajustes de tela ficam na memória não volátil da placa, fora do backup de progresso. Evite apagar toda a flash ao atualizar.

## Brilho e energia

Em **MENU → Tela**, A alterna entre brilho e tempo para apagar. B percorre 10% a 100% em passos de 10% ou 30, 60, 120 e 300 segundos. O ajuste é salvo imediatamente. A luz cai à metade do valor escolhido na metade do prazo. Com a tela apagada, o firmware reduz a frequência de leitura do toque e suspende o desenho. A tabela mostra os valores de fábrica.

| Tempo sem toque | PWM no GPIO 45 | Comportamento |
|---|---|---|
| Até 59 s | 255 | Brilho normal |
| De 60 a 119 s | 128 | Metade do ciclo ativo |
| A partir de 120 s | 0 | Luz de fundo e RGB apagados. O pet e os contadores continuam ativos |
| Primeiro toque com a tela apagada | 255 | Apenas desperta. Solte e toque novamente para executar uma ação |

Em **Energia**, o comando B de 1 s grava a preferência de brilho automático. **Hibernar** coloca a placa em sono profundo pelo período selecionado. Nesse estado, o toque não desperta o S3 e os alarmes podem ser perdidos.

## Teste na placa

- Selecione 40% e 30 s. Confira a redução após 15 s e o apagamento após 30 s. Verifique se o primeiro toque só acorda e se os valores persistem ao reiniciar.
- Agende duas tarefas para o mesmo minuto com sons diferentes. Deixe a tela apagar. Adie a primeira, conclua a segunda e confira o retorno da primeira após cinco minutos.

- Na partida, confira as faixas vermelha, verde, azul, branca e preta, nessa ordem. A indicação Touch 0x38 OK confirma comunicação I²C. A leitura direta por Wire dispensa a biblioteca FT6206. Em caso de falha, o firmware tenta novamente a cada cinco segundos.
- Confira a orientação em paisagem. Toque em Menu e abra uma opção acima e outra abaixo da seleção. Teste Início e Cores. Ao mudar a paleta, confira se o LED acompanha os olhos.
- Deixe o aparelho sem toque. Com a opção automática ligada por padrão, o PWM muda de 255 para 128 após 60 s e para zero após 120 s. O LED apaga junto. O primeiro toque com a tela apagada só desperta. Confira se o cronômetro continuou contando. A hibernação manual é separada e usa o tempo escolhido para acordar.
- Confira o som inicial, o carinho e o aviso do temporizador. Em Sistema, observe a variação do microfone. Se faltar som, consulte o monitor serial a 115200 e confirme a polaridade de AUDIO_EN da sua revisão. Foi usada a indicação LOW para tocar e HIGH para silenciar.
- Falha de touch em 0x38 ou falha de áudio em 0x18 aparece no diagnóstico de inicialização. A ausência de áudio não interrompe a interface.

## Diagnóstico rápido

| Sintoma | O que verificar |
|---|---|
| Preto aparece branco, rosa aparece verde | Confirme a placa e a versão do sketch. O painel IPS usa `invertDisplay(true)` e rotação 1. A cor do LED é calculada separadamente |
| Touch 0x38 FALHA | Confira o modelo capacitivo, SDA 16, SCL 15 e RST 18. Abra o monitor serial a 115200. O firmware tenta novamente, sem exigir o identificador específico da biblioteca FT6206 |
| Touch responde em outra posição | No menu, toque nas linhas superior e inferior e nos controles laterais. A transformação da leitura é `x = y_bruto` e `y = 239 - x_bruto` com limitação às bordas |
| Sem rede depois de gravar | Confira se há um Private.h antigo, se o SSID é de 2,4 GHz e se não manteve B pressionado ao iniciar. Em Menu → Painel, confira o IP |
| Telefone não abre o painel | Conecte os dois à mesma rede. Digite o IP com http:// e o código de dez dígitos mostrado. Ele muda ao reiniciar |
| Temperatura em traços | Aguarde Wi-Fi, relógio e primeira consulta. O indicador expira em 30 minutos. Abra Clima e toque B para atualizar |
| Sem som | Confira ES8311 em 0x18 no monitor serial. Teste o carinho e o temporizador. O menu Volume atua sobre o iPhone |
| Não desperta por toque | Confira se entrou em Hibernar ou Desligar. Só o apagamento automático mantém o touch em funcionamento |

## Ligações usadas

| Componente | GPIO |
|---|---|
| ILI9341 HSPI | SCK 12, MOSI 11, MISO 13, CS 10, DC 46, sem reset dedicado |
| Luz de fundo | 45, PWM ativo alto |
| FT6336G e ES8311 | SDA 16, SCL 15. Touch INT 17 e RST 18 |
| WS2812 | 42, brilho limitado a 60/255 por canal |
| I2S estéreo, 16 bits, 22050 Hz | MCLK 4, BCLK 5, LRCK 7, DOUT 8 e DIN 6 |
| Amplificador 8002E | 1 |

O WS2812 usa a cor RGB565 dos olhos convertida para três canais. A paleta dinâmica muda com o humor. O áudio usa a tarefa MiniSom no núcleo 0 e blocos de até 256 quadros. O microfone serve para exibir o nível em Sistema. A função não faz reconhecimento de voz.

Os testes locais rodam com `python TestesPC/testar.py`. A compilação USB está em [GitHub Actions](https://github.com/samuelenguni-beep/arquedy-mini-s3/actions/workflows/mini-s3.yml). Os testes de software não verificam a orientação real do painel nem os níveis elétricos.
