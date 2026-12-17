# Guia de funções do Arquedy Mini S3

[Início](README.md) · [Instalação e gestos](TOUCH-S3.md) · [Rede, dados e retomada](LEIA-ME.md)

Na faixa lateral, **A** é o primeiro controle e **B** é o segundo. Os nomes mudam conforme a tela. No menu em tela cheia, deslize para trocar de página e toque no ícone desejado. No rosto, puxe do topo para abrir a central. Em jogos e telas internas, as metades esquerda e direita do quadro também executam A e B. A tela inicial tem gestos próprios.

Solte o dedo para confirmar. Um toque curto dura menos de 0,9 s. Para o comando de 1 s, solte entre 0,9 s e 3 s. Para o de 3 s, segure pelo menos 3 s. Um deslocamento grande cancela o toque ou executa um gesto de navegação. Use um dedo de cada vez.

| Situação | Ação |
|---|---|
| Voltar ao rosto | Toque em Início ou segure o primeiro controle por 1 s |
| Escolher a paleta | Toque em Cores, use A para alternar e B para salvar |
| Alerta de água, alarme ou temporizador | Adiar por cinco minutos com A ou dispensar com B |
| Confirmar pareamento | A recusa e B aceita. Confira os códigos antes de aceitar |
| Zerar o cronômetro | Pause com B e segure B por 3 s. As voltas também são apagadas |

## Agenda e ajustes rápidos

- **Menu → Tela** ajusta o brilho, o som do alto-falante, o prazo de espera, o tema e o modo automático. A tela Volume continua controlando o telefone.
- **Menu → Tarefas** percorre a fila com A e testa o som com B. No alerta, A adia e B conclui. Deslize do topo do rosto e toque em Feitas para rever as conclusões.
- Consulte [Agenda e energia](TOUCH-S3.md#agenda-de-tarefas) para cadastrar repetições e horários.

## Guia por tela

### Rotina e treino

As contagens continuam em segundo plano ao voltar ao rosto. Para **pausar**, use B na tela da contagem.

| Tela | A curto | B curto | B segurado e solto |
|---|---|---|---|
| Relógio | Menu | Menu | — |
| Cronômetro | Marca volta enquanto conta. Pausado, abre o menu | Inicia, pausa ou retoma | 3 s com a contagem pausada zera o tempo e apaga as voltas |
| Voltas | Percorre os últimos cinco tempos acumulados | Menu | — |
| Foco | Menu | Inicia ou pausa. Durante a pausa automática, antecipa o próximo foco | 3 s com o foco pausado zera o tempo. Durante a pausa automática, encerra a pausa e zera o ciclo |
| Treino | Registra uma série e reinicia o descanso. A primeira série inicia o treino | Inicia ou pausa o descanso | **1 s encerra e salva o treino ativo**. 3 s com o descanso pausado zera só o descanso |
| Temporizador | Soma 1 min quando zerado | Inicia, pausa ou retoma | 1 s soma 10 min quando zerado. 3 s com a contagem pausada zera |
| Hidratação | Menu | Registra 250 ml | 1 s desfaz um copo |
| Ajustes | Escolhe foco, descanso, meta de água ou lembrete | Altera o valor | 1 s salva e volta ao menu |

Para trocar a duração do foco ou do descanso, primeiro pause e zere a contagem correspondente.

**Configurar um alarme**

1. Em **Alarmes**, toque A para escolher um dos três alarmes.
2. Toque B para editar a hora. Use A para avançar e B para confirmar.
3. Use A para avançar um minuto ou B por 1 s para avançar dez minutos.
4. Toque B para salvar e ativar. Fora da edição, B por 1 s liga ou desliga o alarme selecionado.

### Bluetooth e música

O controle de mídia atua no iPhone. Os efeitos sonoros locais saem pelo ES8311 e têm nível fixo.

**Teste recomendado para iPhone que encontra o pet, mas dá tempo esgotado**

1. Durante o diagnóstico de partida, mantenha o dedo na segunda zona da barra direita, entre 60 e 119 px de altura. Solte quando aparecer o teste sem Wi-Fi. A rede salva permanece intacta.
2. Na tela de perfis, pressione **B de novo por 1 segundo e solte antes de 3**. Procure **Arq Avisos** em **Ajustes → Bluetooth** no iPhone. O iOS pode reapresentar o nome salvo para o mesmo rádio.
3. Se o pet pedir comparação, confira os dois números. B aceita e A recusa. Se pedir digitação, use o número mostrado no pet. Ao retomar um vínculo válido, o código pode não aparecer.
4. Depois de conectar, reinicie sem tocar na tela para testar o Wi-Fi junto com o Bluetooth. Em caso de falha, anote todas as linhas do diagnóstico, sem compartilhar PINs. Compare também com B curto na seleção de perfis.

| Na seleção de perfis | Nome anunciado | Uso |
|---|---|---|
| B curto | Arquedy9 | Controle de música e informações da faixa via AMS |
| B por 1 s | Arq Avisos | Teste ANCS com pedido de segurança ao conectar e tentativa de usar AMS |
| A curto | Arq Som | Teclas de mídia HID, sem dados da faixa |

No uso normal, abra **Bluetooth** no menu. Quando já estiver anunciando, A volta ao menu e B abre Música. **Sem conexão, B por 1 s retorna à seleção de perfis.** Para trocar com o telefone conectado, use o teste ao ligar. Os perfis compartilham o mesmo rádio. A opção de avisos do iPhone continua desligada por padrão. Ative-a em **Painel → Pet** para testar a assinatura de notificações e autorize no iPhone se solicitado.

**Reconexão** — o firmware prepara o BLE antes do Wi-Fi. Se houver vínculos, anuncia o último perfil autenticado. Vínculos de versões antigas usam AMS quando ainda não há perfil salvo. O iPhone decide se reconecta. O Wi-Fi espera 8 s quando não há conexão ou aguarda a autenticação e pelo menos 6 s de conexão. Sem vínculos, escolha o perfil no menu. As consultas HTTPS têm uma pausa durante o pareamento e na tela Bluetooth. Uma operação de rede em andamento pode levar alguns segundos para sair. No modo Portátil, o BLE desliga após 3 minutos sem conexão fora da tela Bluetooth.

**Apagar vínculos** — na tela de diagnóstico Bluetooth, B por 3 s abre uma confirmação. B curto apaga todos os pares do pet e A cancela. Esse procedimento é opcional. Não apaga o progresso nem a rede Wi-Fi.

| Tela | A curto | B curto | B por 1 s |
|---|---|---|---|
| Música / iOS | Próxima faixa | Reproduz ou pausa | Faixa anterior |
| Volume | Diminui | Aumenta | — |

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

| Tela | A curto | B curto |
|---|---|---|
| Painel | Menu | Executa a ação exibida na última linha. Pode ligar o Wi-Fi, criar a rede de configuração ou desligar o Wi-Fi |
| Clima | Alterna entre a leitura atual e três previsões | Atualiza a previsão |
| São Paulo FC | Percorre próximos jogos e resultados | Atualiza a lista exibida |
| Notícias | Passa à próxima notícia. O texto muda de página sozinho | Atualiza os destaques |

A partição **Huge APP** usada no S3 exige gravação por USB. Para preservar os dados, exporte o backup antes de atualizar.

### Pet e aparência

| Tela | A curto | B curto |
|---|---|---|
| Meu pet, Conquistas, Diário e Expressões | Próxima página ou item | Menu |
| Cor dos olhos e Tamanho | Altera a aparência | Salva e volta ao rosto |
| Acessórios | Próximo item | Compra e equipa, ou equipa se já tiver |
| Coleção | Próximo estilo | Compra se necessário, equipa e volta ao rosto |
| Missões, Semana e Sistema | Menu | Menu |

### Energia

Segure B por 3 s na tela inicial para abrir Energia. Dentro de Energia, segure B por 1 s para alternar o brilho automático. A tela apagada por inatividade volta com um toque.

| Tela | A curto | B curto | B por 3 s |
|---|---|---|---|
| Energia | Abre Hibernar | Alterna entre Mesa e Portátil | — |
| Hibernar | Escolhe 30, 60, 120, 240 ou 480 minutos | **Abre Desligar** | **Salva e hiberna** pelo tempo escolhido |
| Desligar | Cancela e volta ao rosto | Sem ação | Salva, confere a gravação e aguarda o corte de energia |

Na hibernação, o toque não acorda a placa e alarmes podem ser perdidos. Aguarde o tempo escolhido ou use reset. Em Desligar, a placa continua alimentada até você cortar a energia. Se aparecer erro de gravação, mantenha o aparelho ligado.

### Jogos

Na seleção, **A** troca de jogo e **B** inicia. No resultado, **A** volta à lista e **B** joga de novo. Para abandonar uma partida e voltar ao rosto, segure A por 1 s e solte.

| Jogo | Como jogar |
|---|---|
| Reflexo | Toque B quando o sinal acender. Antecipar perde a rodada |
| Memória | Aguarde a sequência terminar e repita os toques A e B na mesma ordem |
| Desvio | A escolhe a esquerda e B a direita. Desvie de 12 obstáculos |
| Pedra, papel e tesoura | A muda a escolha e B joga. Ganhe três rodadas |
| Pesca | Toque B quando o marcador estiver na zona verde. Acerte três vezes em 15 s |
| Equilíbrio | A corrige para a esquerda e B para a direita. Aguente 12 s sem sair dos limites |
| Corrida | Comece com A e alterne A e B. Complete 24 toques em menos de 10 s |
| Conta rápida | A se a conta estiver certa, B se estiver errada. Acerte seis contas |
