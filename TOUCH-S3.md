# Arquedy Mini • LCDWIKI ESP32-S3 de 2,8″

Use a versão com FT6336G capacitivo. A seleção do ESP32-S3 ativa este conjunto de pinos automaticamente. O modelo ES3N28P sem digitalizador capacitivo não oferece os comandos necessários.

## Instalação pelo Arduino IDE

1. Baixe o [ZIP desta versão](https://github.com/samuelenguni-beep/arquedy-mini-s3/archive/refs/heads/main.zip), extraia e abra **ArquedyMini/ArquedyMini.ino**.
2. Instale **esp32 by Espressif Systems 3.3.10**, **NimBLE-Arduino 2.6.0**, **Adafruit GFX Library**, **Adafruit BusIO** e **Adafruit ILI9341**. O áudio usa ESP_I2S do pacote ESP32.
3. Selecione **ESP32S3 Dev Module**, **Huge APP (3MB No OTA)**, **Hardware CDC and JTAG** e o tamanho de flash da placa. Use a porta USB da placa. Essa partição não permite atualização OTA.
4. Antes de gravar, configure a rede conforme abaixo.

## Wi-Fi e VPS

O caminho recomendado é copiar [Private.h.example](ArquedyMini/Private.h.example) para **ArquedyMini/Private.h** e editar a cópia na IDE. Esse arquivo fica fora do Git. Se preferir preencher a configuração diretamente, use a alternativa abaixo.

Abra a aba **Config.h** na IDE e preencha as aspas de `ARQ_SSID` e `ARQ_PASSWORD` com uma rede de 2,4 GHz. Grave o sketch por USB. O ícone Wi-Fi aparece na barra superior e **Menu → Painel WiFi** mostra o IP quando conectado.

Se já tiver o **Private.h** do C3, copie-o para a pasta do sketch antes de abrir a IDE. Nesse caso edite apenas o Private.h, que substitui o bloco de credenciais do Config.h. Também é possível fazer uma cópia de **Private.h.example** com esse nome. Guarde os dados apenas localmente. Não publique o Config.h preenchido nem o binário personalizado.

Com SSID preenchido, o S3 usa a rede definida no código. Com SSID vazio, usa a rede salva no painel ou abre Arquedy-Config se não houver rede salva. Na reconexão de um telefone já pareado, o Bluetooth pode iniciar primeiro.

Para usar a VPS, habilite também `ARQ_API_URL` e `ARQ_API_TOKEN` no mesmo arquivo, com a URL HTTPS completa terminando em `/v1/resumo` e o token sem o prefixo Bearer. Sem essas definições o firmware faz as consultas diretas de clima, futebol e notícias. A temperatura pode mostrar traços até a primeira atualização.

## Controles

Menu, central, Tela e som e relógio de repouso usam 320 × 240. No rosto e nas telas internas, o quadro ocupa 240 × 240 pixels. A faixa lateral mostra as ações disponíveis. Os textos menores explicam o que acontece ao segurar e soltar. Alertas e confirmações substituem os atalhos enquanto aguardam resposta.

| Onde | Gesto | Ação |
|---|---|---|
| Aba PET | Toque no rosto ou em Afeto | Carinho |
| Rosto | Segure o rosto por 1 s / 3 s | Relógio / Energia |
| Tela inicial | Toque em PET, FOCO ou STATUS | Mostra o resumo da aba. Toque no quadro ou no controle lateral **Foco** ou **Status** |
| Tela inicial | Deslize na horizontal ou toque em Abas | Alterna entre as quatro abas |
| Tela inicial | Toque em MENU | Abre a lista |
| Menu | Deslize ou use as setas | Troca a página da grade |
| Menu | Toque em um ícone | Abre a opção tocada |
| Jogos e demais telas | Metade esquerda / direita do quadro | Primeira / segunda ação lateral, inclusive comandos longos |
| Barra lateral | Início / Cores | Voltar ao rosto / abrir a paleta |
| Energia | Segure **Mesa** ou **Portátil** por 1 s e solte antes de 3 s | Ativa ou desativa o brilho automático e salva a preferência |
| Sistema | Observe BAT | Tensão no terminal de bateria |
| Inicialização | Mantenha o dedo na segunda área lateral durante a inicialização do touch | Atalho de Bluetooth sem Wi-Fi |

Para as demais funções, use a tabela de comandos do [guia de funções](FUNCOES.md). Confirmar e dispensar alertas têm prioridade. A tela Volume do iPhone controla o telefone. Ajuste o alto-falante em Tela e som.

## Agenda de tarefas

1. No navegador local, entre no painel com o código do S3 e abra **Rotina → Tarefas**. Use horário de Brasília, UTC−3. Sem internet, ajuste em **Relógio local**. O pet inicia offline. Um corte completo de energia pode apagar a hora do sistema. Enquanto ela for inválida os dados podem ser consultados, mas os avisos por horário aguardam ajuste manual ou NTP.
2. Preencha o título de até 40 caracteres, data inicial, hora futura, prioridade, antecedência de 0 a 120 minutos e som Florir, Gotas ou Silencioso. O visor usa texto sem acentos. Selecione os dias para repetir ou deixe todos vazios para ocorrência única. O primeiro dia válido começa na data indicada ou depois. Para alterar uma série, exclua e cadastre de novo.
3. No S3, **Menu → Tarefas** permite avançar com **Próxima** e ouvir a melodia com **Som**. O pré-aviso dura oito segundos. No vencimento, **Adiar** dá mais cinco minutos e **Feito** conclui. A ocorrência seguinte conserva o horário original. Dias perdidos são pulados após concluir a pendência. A prioridade desempata horários iguais. Depois de um minuto sem resposta, a tela mostra ATRASADA. A tarefa continua pendente quando a luz apaga. O som toca uma vez por ativação do alerta, respeitando o silêncio noturno.
4. No rosto, deslize do alto para baixo. A central exibe três itens por vez. **Mais** avança, **Feitas** abre o histórico e **Ajustes** abre Tela e som. O primeiro resumo do dia após o fim do período noturno mostra a quantidade pendente até hoje e a primeira tarefa. O resumo só aparece no rosto com o relógio ajustado.

A memória local conserva 12 tarefas, as 10 conclusões mais recentes, as preferências de tela e som e o último identificador remoto. Elas ficam fora do arquivo de backup do pet. Evite apagar a flash ao atualizar. Uma agenda antiga de oito itens é migrada na primeira inicialização. Veja [Agenda na VPS](api/AGENDA.md) para cadastro remoto e histórico maior.

## Brilho e energia

Em **Menu → Tela e som**, arraste o brilho de 10% a 100% e o volume do S3 de 0 a 100%. Os ajustes são gravados ao soltar. Toque no prazo para alternar 30, 60, 120 e 300 segundos. O tema muda as cores do menu, da central e dos controles rápidos. A paleta do pet é independente. O modo noturno usa os horários de dormir e acordar do painel Pet, limita a luz e silencia inclusive os alarmes.

| Tempo padrão sem toque | Comportamento |
|---|---|
| 30 s | O pet relaxa e a animação desacelera |
| 60 s | O brilho cai gradualmente à metade |
| 3 min | No rosto sem foco ativo, aparece o relógio minimalista e o LED apaga |
| 5 min | A luz apaga e o desenho para. O primeiro toque apenas desperta |
| 15 min | Com a tela apagada, a pausa do loop aumenta para 45 ms |

Prazos menores antecipam o apagamento e podem pular o relógio. Com o automático ligado, 8 s antes do prazo o brilho desce em 5 s até cerca de 25% e apaga em 3 s; ao acordar sobe em 10 s. A configuração anterior de 120 s é preservada. O modo Portátil mantém a política de repouso de rede. O sono profundo continua manual. A hibernação termina 90 s antes do próximo alarme ou aviso de tarefa e também acorda pelo toque (INT no GPIO 17). Com a tela apagada, a CPU cai para 80 MHz; no modo Portátil, com Wi-Fi e Bluetooth desligados, o laço usa light sleep e acorda pelo toque.

**Bateria** — Tela e Sistema mostram a tensão do terminal BAT e, após três minutos, uma tendência para variações maiores que 35 mV. O [manual da LCDWIKI](https://www.lcdwiki.com/res/ES3C28P/2.8inch_IPS_ESP32-S3_ES3C28P_ES3N28P_User_Manual.pdf) descreve o divisor 2:1. O [esquema](https://www.lcdwiki.com/res/ES3C28P/2.8inch_ESP32-S3_Display_Schematic.pdf) não fornece ao firmware um sinal de carga do TP4054. A leitura não confirma presença de bateria, percentual ou carregamento. Com USB e sem bateria, o terminal também pode apresentar tensão.

## Teste na placa

- Selecione 40% e 30 s. Confira a redução após 15 s e o apagamento após 30 s. Verifique se o primeiro toque só acorda e se os valores persistem ao reiniciar.
- Agende duas tarefas para o mesmo minuto com sons diferentes. Deixe a tela apagar. Adie a primeira, conclua a segunda e confira o retorno da primeira após cinco minutos.

- Na partida, confira as faixas vermelha, verde, azul, branca e preta, nessa ordem. A indicação Touch 0x38 OK confirma comunicação I²C. A leitura direta por Wire dispensa a biblioteca FT6206. Em caso de falha, o firmware tenta novamente a cada cinco segundos.
- Confira a orientação em paisagem. Toque em Menu e teste as duas colunas e as setas. Teste Início e Cores. Ao mudar a paleta, confira se o LED acompanha os olhos.
- Deixe o aparelho sem toque. Com a opção automática ligada por padrão, o PWM muda de 255 para 128 após 60 s e para zero após 300 s. O LED apaga aos 180 s. O primeiro toque com a tela apagada só desperta. Confira se o cronômetro continuou contando. A hibernação manual é separada e usa o tempo escolhido para acordar.
- Confira o som inicial, o carinho e o aviso do temporizador. Em Sistema, confira BAT. Se faltar som, consulte o monitor serial a 115200 e confirme a polaridade de AUDIO_EN da sua revisão. Foi usada a indicação LOW para tocar e HIGH para silenciar.
- Falha de touch em 0x38 ou falha de áudio em 0x18 aparece no diagnóstico de inicialização. A ausência de áudio não interrompe a interface.

## Diagnóstico rápido

| Sintoma | O que verificar |
|---|---|
| Preto aparece branco, rosa aparece verde | Confirme a placa e a versão do sketch. O painel IPS usa `invertDisplay(true)` e rotação 1. A cor do LED é calculada separadamente |
| Touch 0x38 FALHA | Confira o modelo capacitivo, SDA 16, SCL 15 e RST 18. Abra o monitor serial a 115200. O firmware tenta novamente, sem exigir o identificador específico da biblioteca FT6206 |
| Touch responde em outra posição | No menu, teste as duas colunas e as setas inferiores. A transformação da leitura é `x = y_bruto` e `y = 239 - x_bruto` com limitação às bordas |
| Sem rede depois de gravar | Confira se há um Private.h antigo, se o SSID é de 2,4 GHz e se não tocou na segunda área lateral ao iniciar. Em Menu → Painel WiFi, confira o IP |
| Telefone não abre o painel | Conecte os dois à mesma rede. Digite o IP com http:// e o código de dez dígitos mostrado. Ele muda ao reiniciar |
| Temperatura em traços | Aguarde Wi-Fi, relógio e primeira consulta. O indicador expira em 30 minutos. Abra Clima e toque em **Atualizar** |
| Sem som | Confira ES8311 em 0x18 no monitor serial. Teste o carinho e o temporizador. O menu Volume do iPhone atua sobre o telefone |
| Não desperta por toque | Em Desligar o toque fica parado: conecte o USB ou aperte RESET. Na hibernação, o toque só acorda se o INT estiver alto ao dormir |
| Não liga ao conectar o USB | O esquema não liga o VBUS a nenhum GPIO. O firmware percebe a subida da tensão de carga no BAT_ADC a cada 20 s. Com o cabo já conectado ou bateria cheia, use RESET |

## Ligações usadas

| Componente | GPIO |
|---|---|
| ILI9341 HSPI | SCK 12, MOSI 11, MISO 13, CS 10, DC 46, sem reset dedicado |
| Luz de fundo | 45, PWM ativo alto |
| FT6336G e ES8311 | SDA 16, SCL 15. Touch INT 17 e RST 18 |
| WS2812 | 42, brilho limitado a 60/255 por canal |
| I2S estéreo, 16 bits, 22050 Hz | MCLK 4, BCLK 5, LRCK 7, DOUT 8. DIN desativado |
| Amplificador 8002E | 1 |
| BAT_ADC | 9, divisor 2:1 |

O WS2812 usa a cor RGB565 dos olhos convertida para três canais. A paleta dinâmica muda com o humor. O áudio usa a tarefa MiniSom no núcleo 0 e blocos de até 256 quadros. O firmware usa somente a saída de áudio.

Os testes locais rodam com `python TestesPC/testar.py`. A compilação USB está em [GitHub Actions](https://github.com/samuelenguni-beep/arquedy-mini-s3/actions/workflows/mini-s3.yml). Os testes de software não verificam a orientação real do painel nem os níveis elétricos.
