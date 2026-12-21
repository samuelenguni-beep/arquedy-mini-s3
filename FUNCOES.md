# Guia de funções do Arquedy Mini S3

[Início](README.md) · [Instalação e gestos](TOUCH-S3.md) · [Rede, dados e retomada](LEIA-ME.md)

Na barra lateral, leia a ação antes de tocar. O texto menor indica o comando prolongado. Por exemplo, quando o cronômetro está em pausa, tocar em **Retomar** continua a contagem e segurar esse mesmo controle por 3 segundos zera o tempo. Em telas internas, a metade esquerda também aciona o primeiro controle e a direita aciona o segundo. No rosto, deslize do topo para abrir a central.

Solte o dedo para confirmar. Um toque curto dura menos de 0,9 s. Para o comando de 1 s, solte entre 0,9 s e 3 s. Para o de 3 s, segure pelo menos 3 s. Um deslocamento grande cancela o toque ou executa um gesto de navegação. Use um dedo de cada vez.

| Situação | Ação |
|---|---|
| Voltar ao rosto | Toque em Início ou segure o primeiro controle por 1 s |
| Escolher a paleta | Toque em **Cores**, depois em **Mudar** e **Salvar** |
| Alerta de água, alarme ou temporizador | **Adiar** por cinco minutos ou **Fechar** |
| Confirmar pareamento | Confira os códigos antes de tocar em **Aceitar** ou **Recusar** |
| Zerar o cronômetro | Toque em **Pausar** e segure **Retomar** por 3 s. As voltas também são apagadas |

## Agenda e ajustes rápidos

- **Menu → Tela e som** ajusta o brilho, o som do alto-falante, o prazo de espera, o tema e o modo automático. A tela Volume do iPhone controla o telefone.
- **Menu → Tarefas** mostra a fila. Toque em **Próxima** para avançar ou **Som** para ouvir o alerta. No vencimento, escolha **Adiar** ou **Feito**. Deslize do alto do rosto e toque em **Feitas** para rever as conclusões.
- Consulte [Agenda e energia](TOUCH-S3.md#agenda-de-tarefas) para cadastrar repetições e horários.

## Guia por tela

### Rotina e treino

As contagens continuam ao voltar ao rosto. Use **Pausar** para interromper uma contagem e **Retomar** para continuar.

| Tela | Primeiro controle | Segundo controle | Segurar o segundo controle |
|---|---|---|---|
| Relógio | Menu | — | — |
| Cronômetro | Marca volta enquanto conta. Pausado, abre o menu | Inicia, pausa ou retoma | 3 s com a contagem pausada zera o tempo e apaga as voltas |
| Voltas | Percorre os últimos cinco tempos acumulados | Menu | — |
| Foco | Menu | Inicia ou pausa. Durante a pausa automática, antecipa o próximo foco | 3 s com o foco pausado zera o tempo. Durante a pausa automática, encerra a pausa e zera o ciclo |
| Treino | Registra uma série e reinicia o descanso. A primeira série inicia o treino | Inicia ou pausa o descanso | **1 s encerra e salva o treino ativo**. 3 s com o descanso pausado zera só o descanso |
| Temporizador | Soma 1 min quando zerado | Inicia, pausa ou retoma | 1 s soma 10 min quando zerado. 3 s com a contagem pausada zera |
| Hidratação | Menu | Registra 250 ml | 1 s desfaz um copo |
| Ajustes | Escolhe foco, descanso, meta de água ou lembrete | Altera o valor | 1 s salva e volta ao menu |

Para trocar a duração do foco ou do descanso, primeiro pause e zere a contagem correspondente.

**Configurar um alarme**

1. Em **Alarmes**, toque em **Próximo** para escolher um dos três alarmes.
2. Toque em **Editar** e use **+1 h** para ajustar a hora.
3. Toque em **Minutos**. Use **+1 min** ou segure **Salvar** por 1 s para somar dez minutos.
4. Dê um toque curto em **Salvar** para ativar. Fora da edição, segure **Editar** por 1 s para ligar ou desligar o alarme selecionado.

### Bluetooth e música

O controle de mídia atua no iPhone. Os efeitos sonoros locais saem pelo ES8311 e usam o volume de **Tela e som**.

**Teste recomendado para iPhone que encontra o pet, mas dá tempo esgotado**

1. Durante o diagnóstico de partida, mantenha o dedo na segunda zona da barra direita, entre 60 e 119 px de altura. Solte quando aparecer o teste sem Wi-Fi. A rede salva permanece intacta.
2. Na tela de perfis, pressione **iPhone por 1 segundo e solte antes de 3**. Procure **Arq Avisos** em **Ajustes → Bluetooth** no iPhone. O iOS pode reapresentar o nome salvo para o mesmo rádio.
3. Se o pet pedir comparação, confira os dois números. Escolha **Aceitar** ou **Recusar**. Se pedir digitação, use o número mostrado no pet. Ao retomar um vínculo válido, o código pode não aparecer.
4. Depois de conectar, reinicie sem tocar na tela para testar o Wi-Fi junto com o Bluetooth. Em caso de falha, anote todas as linhas do diagnóstico, sem compartilhar PINs. Compare também com um toque curto em **iPhone** na seleção de perfis.

| Na seleção de perfis | Nome anunciado | Uso |
|---|---|---|
| iPhone | Arquedy9 | Controle de música e informações da faixa via AMS |
| iPhone por 1 s | Arq Avisos | Teste ANCS com pedido de segurança ao conectar e tentativa de usar AMS |
| HID | Arq Som | Teclas de mídia HID, sem dados da faixa |

Abra **Bluetooth** no menu. Durante o anúncio, **Menu** volta à grade e **Música** abre o controle de mídia. Sem conexão, segure **Música** por 1 s para voltar à seleção de perfis. Para trocar com o telefone conectado, use o teste ao ligar. Ative os avisos em **Painel → Pet** e autorize no iPhone se solicitado.

**Reconexão** — o firmware prepara o BLE antes do Wi-Fi. Se houver vínculos, anuncia o último perfil autenticado. Vínculos de versões antigas usam AMS quando ainda não há perfil salvo. O iPhone decide se reconecta. O Wi-Fi espera 8 s quando não há conexão ou aguarda a autenticação e pelo menos 6 s de conexão. Sem vínculos, escolha o perfil no menu. As consultas HTTPS têm uma pausa durante o pareamento e na tela Bluetooth. Uma operação de rede em andamento pode levar alguns segundos para sair. No modo Portátil, o BLE desliga após 3 minutos sem conexão fora da tela Bluetooth.

**Apagar vínculos** — Na tela de diagnóstico Bluetooth, segure **Música** por 3 s. Escolha **Apagar** para remover todos os pares ou **Cancelar** para preservá-los. O progresso e a rede Wi-Fi são mantidos.

| Tela | Primeiro controle | Segundo controle | Segundo controle por 1 s |
|---|---|---|---|
| Música do iPhone | Próxima faixa | Reproduz ou pausa | Faixa anterior |
| Volume do iPhone | Diminui | Aumenta | — |

### Como ler o diagnóstico Bluetooth

| Indicador | Significado |
|---|---|
| N / E / U | Conexões entregues ao aplicativo, etapa atual e etapa antes da última desconexão |
| G / F | Eventos de conexão GAP observados e último erro de conexão diferente de zero. G−1 indica que não foi possível registrar o monitor |
| C | Status da última mudança de criptografia. −1 significa que não foi observada e 0 indica sucesso nesse evento |
| S / D | Retorno da solicitação de segurança e motivo de desconexão ou erro interno. S0 sozinho não confirma pareamento |
| A / R / X | Anúncio ativo (1 ou 0), partidas de anúncio feitas pelo firmware e último motivo de término informado pelo rádio |
| T | 1 indica que o pet conseguiu assinar os avisos ANCS. T0 é esperado quando os avisos estão desativados |

**N0 G0 A1** significa que o pet está anunciando sem ter observado um evento de conexão. Não prova que o iPhone não tentou. **N0 G1 F62**, por exemplo, mostra um evento de falha antes de o aplicativo receber a conexão. F pode permanecer com um erro anterior depois de uma nova tentativa. E6 indica autenticação, E7 busca de música, E8 música pronta e E10 controle HID pronto. Os indicadores são reiniciados na abertura de um novo perfil.

### Wi-Fi e consultas

| Tela | Primeiro controle | Segundo controle |
|---|---|---|
| Painel WiFi | Menu | Executa a ação exibida na última linha. Pode ligar o Wi-Fi, criar a rede de configuração ou desligar o Wi-Fi |
| Clima | Alterna entre a leitura atual e três previsões | Atualiza a previsão |
| São Paulo FC | Percorre próximos jogos e resultados | Atualiza a lista exibida |
| Notícias | Passa à próxima notícia. O texto muda de página sozinho | Atualiza os destaques |

### Arquedy Fit (Ritmo)

Requer a API na VPS com a ponte do Ritmo ([FIT.md](FIT.md)). As duas telas ficam em **MENU → Sistema e Ritmo**.

| Tela | Primeiro controle | Segundo controle | Segundo controle segurado |
|---|---|---|---|
| Ritmo sem vínculo | — | **Gerar codigo** (vale 5 min; confirme em Perfil → Arquedy Mini no Ritmo) | — |
| Ritmo | **Proximo**: nível, semana, peso e avaliação | **Atualizar** agora | — |
| Treino Ritmo | **Confirmar** a série ou o cardio exibido | **Atualizar** (sem descanso) ou **Pausar**/**Retomar** o descanso | 1 s: **Ajustar** quantidade, depois carga |
| Ajustando | **Menos** | **Mais** | 1 s: avança o campo |
| Fila parada | — | **Tentar** enviar de novo | 3 s: **Descartar** o primeiro evento (confira no Ritmo antes) |
| Hidratação com vínculo | Menu | **+250ml** no Ritmo | 1 s: desfaz o último copo do Mini no dia |

A partição **Huge APP** usada no S3 exige gravação por USB. Para preservar os dados, exporte o backup antes de atualizar.

### Pet e aparência

| Tela | Primeiro controle | Segundo controle |
|---|---|---|
| Status do pet, Conquistas, Diário e Expressões | Próxima página ou item | Menu |
| Cor dos olhos e Tamanho dos olhos | Altera a aparência | Salva e volta ao rosto |
| Acessórios | Próximo item | Compra e equipa, ou equipa se já tiver |
| Coleção | Próximo estilo | Compra se necessário, equipa e volta ao rosto |
| Missões, Semana e Sistema | Menu | — |

### Energia

Segure o rosto por 3 s para abrir Energia. Segure o segundo controle por 1 s para alternar o brilho automático. Um toque curto muda o modo de energia: Mesa → Portátil → Automático. No Automático o modo segue a bateria (Portátil na bateria, Mesa na tomada) sem gravar na flash a cada troca.

| Tela | Primeiro controle | Segundo controle | Segundo controle por 3 s |
|---|---|---|---|
| Energia | Abre Hibernar | Mesa → Portátil → Automático | — |
| Hibernar | Escolhe 30, 60, 120, 240 ou 480 minutos | **Abre Desligar** | **Salva e hiberna** pelo tempo escolhido |
| Desligar | Cancela e volta ao rosto | Sem ação | Salva, confere a gravação e desliga até o USB ser conectado |

Na hibernação, a placa acorda no fim do tempo escolhido, 90 s antes do próximo alarme ou aviso de tarefa, ou com um toque na tela. Com um alarme a menos de dois minutos, ela não hiberna. Cronômetro, foco, temporizador e lembretes contam o tempo dormido; o pet não envelhece. Em Desligar, a tela, o toque, o som e o processador param e a placa confere a bateria a cada 20 s. Ao conectar o USB, a carga sobe a tensão e o pet liga de novo em até 20 s. Se o cabo já estava conectado, tire e conecte de novo, ou aperte RESET. Com a bateria cheia a subida pode ser pequena demais; use RESET. O LED RGB e os reguladores não têm chave e continuam alimentados. Se aparecer erro de gravação, mantenha o aparelho ligado.

### Jogos

Toque em **Próximo** para trocar de jogo e **Jogar** para iniciar. No resultado, escolha **Jogos** ou **Repetir**. Para sair, toque em **Início**.

| Jogo | Como jogar |
|---|---|
| Reflexo | Quando acender, toque em **Tocar** ou na metade direita. Antecipar perde a rodada |
| Memória | Espere aparecer Sua vez. Repita a sequência de **Esquerda** e **Direita** |
| Desvio | Toque em **Esquerda** ou **Direita** para desviar de 12 obstáculos |
| Pedra, papel e tesoura | Use **Mudar** para escolher e **Jogar** para confirmar. Ganhe três rodadas |
| Pesca | Toque em **Pescar** quando o marcador entrar na zona verde. Acerte três vezes em 15 s |
| Equilíbrio | Corrija com **Esquerda** ou **Direita** durante 12 s |
| Corrida | Comece pela esquerda e alterne os lados. Complete 24 toques em menos de 10 s |
| Conta rápida | Toque em **Certo** ou **Errado** para avaliar cada uma das seis contas |
| Par ou ímpar | Toque em **Par** ou **Ímpar** para o número exibido, em até 3 s. Oito rodadas, sem recorde gravado |
| Maior número | Toque no lado do número maior (**Esquerda** ou **Direita**), em até 3 s. Oito rodadas, sem recorde gravado |
