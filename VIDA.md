# Arquedy Vida

## Primeiros minutos

1. Antes da atualização, exporte o progresso em **Painel → Dados**. Mantenha uma cópia local de `Private.h`. A agenda tem armazenamento próprio e não faz parte do arquivo de progresso.
2. Abra o projeto S3 na IDE e siga a [gravação por USB](README.md#primeira-gravação). Reutilize seu arquivo privado. Não habilite a opção de apagar toda a flash. A experiência local independe de novas chaves.
3. Na aba **PET**, toque em **Casa**, **MEU PET** ou **Carta** logo abaixo dos olhos. Se o visor estiver apagado, o primeiro toque só desperta. Os botões ficam disponíveis fora do horário de sono.
4. No navegador, abra o painel local com o código mostrado na placa. A aba **Vida** mostra a personalidade inicial e atual, o humor, as medalhas e o diagnóstico. **Hoje → Atualizar** recarrega a leitura.

### Interações

| Ação | Resultado |
|---|---|
| Passe o dedo devagar no rosto, de preferência na vertical | O olhar acompanha o toque. Um carinho lento acalma e produz um ronronar |
| Faça movimentos rápidos curtos de ida e volta | Cócegas e risada |
| Trace um círculo ou coração dentro do rosto, iniciando o coração na reentrância superior | Tontura ou olhos de coração. É uma heurística de trajetória, sensível ao desenho |
| Toque repetidamente | A irritação sobe e depois diminui por minuto conforme a paciência |
| Deixe o pet acordado sem interação | Ele pode brincar com uma bola no modo Mesa. Foco, sono e avisos têm prioridade |
| Toque em Casa e depois no cenário | Jardim, quarto, estúdio e sala de jogos. Toque na parte inferior para voltar |
| Toque em MEU PET | Fase, cinco traços e pontos mensais. Toque de novo para voltar |
| Toque em Carta* | Leia a mensagem nova. Ela pode ser reaberta mesmo sem rede |

Os gestos usam um dedo. Deslize reto na horizontal para mudar de aba e puxe do topo para abrir a central. Os sons seguem o volume e o horário de silêncio. O microfone permanece desligado.

O DNA nasce uma vez. Cada traço pode mudar até 25 pontos para cada lado. Explorar a casa, vencer jogos, fazer carinho e terminar focos afetam os traços. As seis fases dependem do XP, com mudanças de tamanho e adereços na casa. Cada foco vale 3 pontos mensais, cada tarefa concluída vale 2 e cada vitória vale 1. Com 15 pontos, a medalha do mês fica na coleção de 12 meses. A pontuação reinicia ao virar o mês. O jardim muda com o progresso, a hora local e a previsão recente de chuva.

## Regras do painel

Escolha até quatro combinações de condição, valor e reação. Uma regra dispara no máximo uma vez por dia de uso normal, enquanto o rosto estiver visível e sem interrupção prioritária. Uma edição rearma a regra alterada. Comemoração e risada podem tocar som. As demais reações são visuais. Nenhuma regra comanda cargas ou máquinas.

| Condição | Critério |
|---|---|
| Hora / sexta-feira | Hora exata ou sexta a partir da hora configurada, de 0 a 23 |
| Tarefas | 1 a 12 conclusões locais no dia |
| Ausência | 1 a 24 horas. Também verifica os primeiros 30 segundos após o retorno |
| Calor | Temperatura externa recente de 0 a 60 °C, com limite inclusivo |
| MQTT | A VPS recebeu um aviso no tópico configurado |
| CPU | De 1 a 100%, amostra do sistema Linux visível em /proc/stat |
| São Paulo | Último placar concluído com sigla SAO e data de hoje |

Use **Vida → Salvar regras**. Exemplo de teste rápido: configure a hora atual e a reação Carinho, salve e volte ao rosto. O relógio precisa estar acertado. Os diagnósticos de RAM e tempo de desenho são amostras desde a inicialização. O contador de gravações cobre apenas a personalidade.

## Dados e recuperação

O registro local tem 328 bytes na compilação de teste. Duas cópias alternadas, com versão, sequência, verificação de integridade e releitura, protegem o registro anterior. A gravação acompanha os pontos de salvamento do firmware e a hibernação manual. Uma interrupção brusca pode perder alterações desde o último salvamento, em geral até dez minutos. Os contadores não avançam durante o sono profundo.

O backup **ARQ2** inclui DNA, traços, regras, carta e sete datas de atividade. Não inclui Wi-Fi, tokens ou agenda. A restauração de **ARQ9** preserva a personalidade atual. Guarde a cópia antiga caso precise retornar ao firmware anterior. Não use o mesmo backup em duas placas conectadas ao mesmo serviço, pois ele contém o identificador aleatório do pet.

## Extensão opcional da VPS

O firmware antigo e o novo funcionam com o resumo e a agenda existentes. Para ativar a memória remota, use uma chave adicional. O serviço é destinado a um proprietário por instalação.

### Instalação existente com Docker Compose

Faça backup do volume de dados e do arquivo privado de configuração. Em um checkout Git limpo desta revisão na VPS, execute na raiz:

```bash
bash api/atualizar-vida.sh
```

O script procura o serviço padrão em 127.0.0.1:18765. Usa a revisão local do Git, copia o arquivo privado para uma instalação separada, preserva as chaves existentes e cria as ausentes. Testa a imagem antes da troca, reutiliza o projeto e o volume do Compose e tenta restaurar a imagem anterior se os testes finais falharem. Usa o docker direto se o usuário estiver no grupo docker; senão pede sudo, apenas para o Docker. Quem tem Compose personalizado deve revisar as diferenças e fazer a atualização manual do serviço. Não execute o instalador antigo da agenda para esta atualização.

### Instalação nova ou personalizada

Siga [o guia da API](api/README.md). Acrescente ao arquivo privado `api/.env` uma linha LIFE_TOKEN com uma chave alfanumérica aleatória e independente, de 32 a 128 caracteres. Para gerar uma chave local use `openssl rand -hex 32`. Recrie o serviço com `docker compose up -d --build api` na pasta da instalação. O banco novo fica em `/data/vida.sqlite`, no mesmo volume persistente da agenda. Não remova o volume ao atualizar.

### Conexão com a placa

1. Encaminhe **POST /v1/vida** no proxy HTTPS existente, preservando Authorization e sem cache. Um POST sem chave deve responder 401. Um 404 pode indicar chave ausente, inválida, reutilizada ou rota não encaminhada.
2. Adicione apenas estas definições ao arquivo privado local e grave pelo USB. Substitua o domínio e a chave pelos valores reais, sem compartilhar o arquivo.

```cpp
#define ARQ_LIFE_URL "https://api.exemplo.com/v1/vida"
#define ARQ_LIFE_TOKEN "mesmo-valor-de-LIFE_TOKEN"
```

3. Acerte o relógio, conecte o Wi-Fi, aguarde as consultas prioritárias e confira **Vida → Saúde do dispositivo**. Sem as duas definições o firmware não envia esses dados.

A placa envia apenas o identificador aleatório, a data, os totais diários de carinhos contabilizados, focos, tarefas e vitórias, e seis faixas de conclusão de foco. Títulos de tarefas e mensagens do telefone ficam fora desta rota. A agenda opcional continua com seu protocolo separado. O servidor mantém os maiores totais por pet e dia. Reenvios não somam em duplicidade. O relógio usa UTC−3. O histórico remoto permanece até a remoção do banco pelo proprietário. Lacunas de mais de sete dias offline não são reconstruídas.

A sincronização usa a tarefa HTTPS existente, normalmente a cada 5 minutos, ou 10 após falha. A VPS consolida na mudança de dia ou após receber o histórico pendente. A carta local funciona de imediato e a remota pode substituí-la uma vez por dia. Com pelo menos três focos na mesma faixa de quatro horas, o pet sugere um horário baseado nas conclusões. O serviço também considera recordes e aniversários.

### Ollama e MQTT

São independentes e vêm desligados. Veja [o exemplo de ambiente](api/.env.example). Recrie o contêiner após alterar a configuração.

- **Ollama** — defina LIFE_OLLAMA_URL com a rota /api/generate acessível a partir do contêiner e LIFE_MODEL com um modelo instalado. Use uma rede privada. O modelo recebe estatísticas agregadas, com limite de uma geração por pet e dia. O texto é limitado a 100 caracteres visíveis em ASCII. Se houver falha, a VPS usa uma carta por modelo de texto.
- **MQTT** — defina LIFE_MQTT_HOST, LIFE_MQTT_TOPIC, LIFE_MQTT_USER e LIFE_MQTT_PASSWORD para um broker TLS na porta 8883. Use acesso de leitura somente ao tópico necessário. Uma mensagem não retida com 1 ativa o sinal por até 15 minutos na VPS. Uma mensagem com 0 limpa o sinal. A alteração chega na próxima consulta. Configure uma regra MQTT no painel. Os alertas não são de tempo real.
- **CPU** — o valor representa a utilização vista pelo processo Linux ao longo de aproximadamente 30 segundos. Não equivale ao consumo exclusivo do contêiner. A placa descarta amostras de CPU e MQTT após 15 minutos sem atualização.

## Validação em bancada

1. Exporte o backup antigo, atualize sem apagar a flash e confirme progresso, agenda e pareamento.
2. Teste com Wi-Fi indisponível. Faça carinho, mude de cenário, abra a central, configure foco e confirme que um alarme tem prioridade.
3. Salve regras, hiberne pelo menu e confira a persistência após acordar. Faça um backup novo e verifique sua restauração em uma placa de teste.
4. Com VPS configurada, confira o tempo desde a sincronização no painel. Interrompa a rede e religue. Confira se as contagens não duplicaram.
5. Compare tempo de desenho, heap livre, resposta do touch e áudio com BLE e HTTPS ativos. Meça corrente em Mesa, Portátil e hibernação com instrumento externo antes de estimar autonomia.
