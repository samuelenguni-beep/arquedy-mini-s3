# Agenda remota do S3

A agenda local funciona sozinha. Ative a parte remota para cadastrar tarefas no celular fora da rede de casa e guardar um histórico mais longo. O serviço atende uma placa S3 por banco. O endpoint de resumo e sua chave atual continuam independentes.

## Atualizar uma VPS que já usa a API

1. Confira a origem com `git remote -v` na pasta da instalação. Use o código de **arquedy-mini-s3**, branch **s3-agenda-tela** enquanto o PR estiver aberto. Se a instalação usa o repositório C3, mantenha a cópia anterior e extraia o S3 em outra pasta. Preserve o arquivo local `.env`, o nome do projeto Compose, a porta e o túnel. Não inicie dois serviços concorrentes na mesma porta. Revise personalizações locais antes do deploy.
2. Dentro da pasta `api` do S3 com o arquivo `.env` existente e API_TOKEN válido, execute o bloco. Ele gera uma chave exclusiva apenas se ainda não houver uma entrada ativa para ela. Uma entrada vazia precisa ser preenchida. Guarde a chave em local privado.

```bash
umask 077
test -f .env && grep -q '^API_TOKEN=' .env && (
  grep -q '^AGENDA_TOKEN=' .env || printf '\nAGENDA_TOKEN=%s\n' "$(openssl rand -hex 32)" >> .env
  chmod 600 .env
  grep -Eq '^AGENDA_TOKEN=[0-9a-f]{64}$' .env && sudo docker compose up -d --build
)
sudo docker compose ps
curl -s -o /dev/null -w '%{http_code}\n' http://127.0.0.1:18765/v1/agenda
curl -s -o /dev/null -w '%{http_code}\n' -X POST http://127.0.0.1:18765/v1/agenda/list
```

Os códigos esperados são 200 para o formulário e 401 para a consulta sem chave. A primeira instalação da API está no [guia da VPS](README.md). O volume Docker `agenda` contém `/data/agenda.sqlite`. Inclua esse volume no backup. Evite `docker compose down -v`, que remove volumes. Mantenha o mesmo banco ao atualizar, pois os IDs de entrega precisam continuar crescentes.

3. No proxy HTTPS existente, encaminhe também `/v1/agenda`, `/v1/agenda/list`, `/v1/agenda/add` e `/v1/agenda/sync` ao mesmo serviço, sem cache e preservando Authorization. Mantenha o painel HTTP do ESP restrito à rede local.
4. Acrescente as duas linhas abaixo ao seu **Private.h** local. Use o domínio real e copie o valor de AGENDA_TOKEN do arquivo privado, sem o prefixo Bearer. Mantenha as definições atuais de Wi-Fi e resumo. Não publique credenciais ou binários personalizados.

```cpp
#define ARQ_AGENDA_URL "https://api.exemplo.com/v1/agenda/sync"
#define ARQ_AGENDA_TOKEN "sua-chave-exclusiva-de-64-caracteres"
```

5. Grave a placa. No navegador abra **https://api.exemplo.com/v1/agenda** no seu domínio, sem barra final. Informe a chave no campo privado e toque em Consultar S3. A chave fica somente na página aberta. Agende uma tarefa com alguns minutos de folga. Consulte novamente para ver a entrega e, após concluir no S3, o histórico.

## Limites e entrega

- O painel remoto cadastra e consulta. Exclua pelo painel local depois da entrega. A fila na VPS comporta até 256 cadastros em ordem de entrada. Cada resposta envia um item. O S3 grava tarefa e ID juntos antes de confirmar na próxima consulta. Uma repetição da mesma entrega é ignorada. Com 12 tarefas ativas na placa, os próximos cadastros ficam aguardando espaço.
- Em modo Mesa, com Wi-Fi, hora válida, memória e rádio disponíveis, o S3 tenta sincronizar a cada minuto. Após receber uma tarefa, tenta de novo em cerca de 5 segundos. Em caso de falha, aguarda cerca de 3 minutos. Jogos, pareamento, outras consultas e repouso do Wi-Fi adiam o envio. Em Portátil a rede pode dormir por 6 horas. Para avisos urgentes, use o painel local ou confirme que a tarefa já aparece na placa.
- O S3 envia título e horário das pendências e das 10 conclusões mais recentes. O servidor retém as conclusões recebidas e mostra 50 por página. Se houver mais de 10 conclusões entre conexões, as mais antigas desse intervalo podem faltar. Eventos com mesmo título e segundo são consolidados. A lista ativa da VPS é uma fotografia da última conexão. A sincronização não restaura automaticamente a placa após apagar a flash.
- Para usar apenas a agenda local, deixe as duas definições desativadas. Sem AGENDA_TOKEN de pelo menos 32 caracteres na VPS, as rotas da agenda respondem 404.
