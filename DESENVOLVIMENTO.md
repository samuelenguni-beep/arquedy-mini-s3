# Desenvolvimento e validação do S3

O firmware deriva do [commit d0478e3 testado na placa](https://github.com/samuelenguni-beep/arquedy-mini/tree/d0478e3554b1d52281e8176147fc6855a3ba4f0d). O repositório do S3 tem histórico independente. Abra alterações para a main deste repositório. O perfil PlatformIO e o sketch de diagnóstico de rádio da placa C3 ficaram no projeto original.

## Compilação e testes automatizados

O [fluxo de integração](.github/workflows/mini-s3.yml) compila o sketch sem credenciais e verifica uma segunda compilação com um Private.h fictício para a API. Somente os binários do modo direto são anexados. Para personalizar a rede ou habilitar a VPS, compile localmente. Não publique a pasta de saída.

```sh
python3 TestesPC/testar.py
python3 -m unittest discover -s api
arduino-cli compile --fqbn esp32:esp32:esp32s3:PartitionScheme=huge_app,USBMode=hwcdc ArquedyMini
```

Instale antes as dependências do [guia da placa](TOUCH-S3.md). A suíte de computador usa substitutos dos componentes Arduino, incluindo o display antigo apenas na simulação compartilhada. A suíte verifica abas de dia e à noite, pacotes do digitalizador, temporização, rádio, energia, rede, fontes online e falhas de conexão. Para conferir o hardware real use o roteiro abaixo.

## Mapa do projeto

| Arquivo | Responsabilidade |
|---|---|
| [ArquedyMini.ino](ArquedyMini/ArquedyMini.ino) e [App.h](ArquedyMini/App.h) | Inicialização, despacho dos gestos, navegação, desenho e relógios em segundo plano |
| [Config.h](ArquedyMini/Config.h) | Seleção da placa, opções de compilação, rede inicial opcional e fuso padrão UTC−3 |
| [Core.h](ArquedyMini/Core.h) | Debounce, contadores, estado do pet, registros antigos e interpretação de mensagens AMS |
| [Life.h](ArquedyMini/Life.h) e [Face.h](ArquedyMini/Face.h) | Humor, expressões, missões, diário e desenho do rosto |
| [Assistant.h](ArquedyMini/Assistant.h) | Alarmes, hidratação, temporizador e configurações |
| [Arcade.h](ArquedyMini/Arcade.h) e [Screens.h](ArquedyMini/Screens.h) | Regras dos oito jogos, histórico, pontuação e telas |
| [Portal.h](ArquedyMini/Portal.h) e [Panel.h](ArquedyMini/Panel.h) | Rede, servidor HTTP, interface do navegador, backup e atualização OTA |
| [Phone.h](ArquedyMini/Phone.h) | Conexão BLE, AMS, HID, notificações ANCS e hora do telefone |
| [BoardS3.h](ArquedyMini/BoardS3.h) e [FT6336.h](ArquedyMini/FT6336.h) | SPI, I²C, inversão IPS, PWM, WS2812, leitura e transformação de coordenadas |
| [TouchInput.h](ArquedyMini/TouchInput.h) e [ControlsS3.h](ArquedyMini/ControlsS3.h) | Reconhecimento e cancelamento de gestos, abas, barra lateral e inatividade |
| [Dashboard.h](ArquedyMini/Dashboard.h) e [IndexedCanvas.h](ArquedyMini/IndexedCanvas.h) | Abas, cartões e paleta compartilhada |
| [SoundS3.h](ArquedyMini/SoundS3.h) | Codec e saída I²S sem captura de áudio |
| [Surface.h](ArquedyMini/Surface.h) | Menu, central, relógio de repouso e ajustes em 320 × 240 |
| [Agenda.h](ArquedyMini/Agenda.h) | Fila, histórico, migração e recorrência |
| [AgendaSync.h](ArquedyMini/AgendaSync.h) | Sincronização HTTPS com fila persistente na VPS |
| [Summary.h](ArquedyMini/Summary.h) e [api](api/README.md) | Validação do resumo da VPS e serviço opcional |

## Executar os testes no computador

Use C++17 com as verificações de `assert` habilitadas. A partir da raiz, em um terminal Bash com g++:

```bash
set -eu
mkdir -p build
for test in core life assistant arcade faces
do
  g++ -std=c++17 "ArquedyMini/tests/$test.cpp" -o "build/$test"
  (cd build && "./$test")
done
```

No Windows, abra o Developer PowerShell do Visual Studio com as ferramentas C++ instaladas.

```powershell
New-Item -ItemType Directory -Force build | Out-Null
Push-Location build
try {
    foreach ($test in 'core','life','assistant','arcade','faces') {
        cl.exe /nologo /EHsc /std:c++17 "/Fe:$test.exe" "../ArquedyMini/tests/$test.cpp"
        if ($LASTEXITCODE) { throw "Erro ao compilar $test" }
        & "./$test.exe"
        if ($LASTEXITCODE) { throw "Falha em $test" }
    }
} finally {
    Pop-Location
}
```

Os quatro primeiros programas verificam botões, contagem de tempo, CRC, migração, missões, calendário, alarmes e jogos. O quinto gera `faces.raw`, uma sequência de 28 quadros RGB565 de 128 × 128 pixels. Os testes locais não medem consumo, estabilidade da conexão ou comunicação física com a tela.

## Roteiro na placa

- [ ] Verificar o sketch principal no Arduino IDE e anotar uso de flash e RAM. Conferir a capacidade real do módulo antes de selecionar partições.
- [ ] Iniciar o cronômetro, voltar ao rosto, conferir o brilho aos 60, 180 e 300 s com o prazo de 5 min e despertar com um toque. Verificar se a contagem continuou.
- [ ] Confirmar que o painel abre pela rede de configuração e depois pela rede doméstica. Conferir se o código muda após reiniciar.
- [ ] Concluir uma missão, salvar um ajuste e conferir os dados após reiniciar. Testar restauração somente com uma cópia própria e recuperável.
- [ ] Comparar AMS, HID e ANCS. Registrar separadamente conexão, autenticação, controle e leitura de faixa.
- [ ] Testar o perfil portátil na bateria e confirmar que o dispositivo continua respondendo sem rede.

## Persistência e compatibilidade

O namespace NVS `arquedy` mantém pares de registros com sequência e CRC. As chaves `a/b` são o legado da 0.1, `v4a/v4b` guardam o pet, `auxA/auxB` guardam a rotina e `plus1/plus2` guardam dados adicionais. Preserve as estruturas ou implemente uma migração antes de mudar seu formato. O backup da 0.9 contém progresso e preferências em formato próprio. Trate-o como dado pessoal. As credenciais da rede ficam fora desse arquivo.

## Antes de enviar mudanças

Revise `git status --short` e `git diff --cached`. Confira se há credenciais no código, imagens ou logs. O modelo de configuração deve permanecer vazio. A pasta de testes é exclusiva do computador. Use o Arduino IDE ou o fluxo de compilação do S3. A partição Huge APP requer gravação USB.

## Serviços e energia da série 0.9

- [Bulletin.h](ArquedyMini/Bulletin.h) lê trechos de JSON e RSS com limites de tamanho. [Online.h](ArquedyMini/Online.h) organiza as consultas HTTPS e o cache em RAM. A tarefa de consulta entrega um lote por vez para o loop da interface.
- [Power.h](ArquedyMini/Power.h) controla o repouso, a atualização parcial e a chave resume1 para retomar contadores em desligamentos confirmados.
- [TestesPC](TestesPC/testar.py) exercita o código em uma cópia temporária. Rode também os testes em ArquedyMini/tests. Na placa confira o espaço de programa, o heap livre durante HTTPS e a reconexão do iPhone depois de um ciclo de economia.

## Bluetooth 0.9.3

[RadioPolicy.h](ArquedyMini/RadioPolicy.h) define os perfis e intervalos. [Phone.h](ArquedyMini/Phone.h) instala um observador GAP e conserva o processamento padrão do NimBLE-Arduino. O perfil Arq Avisos segue a sequência de solicitação de segurança ao conectar do [exemplo ANCS da Espressif](https://github.com/espressif/esp-idf/tree/master/examples/bluetooth/nimble/ble_ancs). Implementação própria para Arduino, com nome na resposta de varredura e solicitação ANCS no anúncio principal. O último perfil autenticado fica na chave bleMode. A presença de vínculo é verificada antes de reabrir o perfil. Os callbacks não escrevem na flash.

Na placa, compare os três perfis com e sem Wi-Fi, a troca de perfil desconectado, a retomada após reset e a saída do modo Portátil. Confirme música, avisos opcionais e atualização das consultas ao sair da tela de diagnóstico. Não publique dados de pareamento nos relatórios.

## Memória do display e consultas online

O IndexedCanvas mantém um índice por pixel e expande cada trecho alterado para RGB565 na saída. A paleta de 256 cores é compartilhada pelas telas e mantém os índices estáveis entre quadros. Ao acrescentar cores, mantenha o total do firmware dentro desse limite.

O quadro lógico 128 × 128 ocupa 16.384 bytes, além de 512 bytes de paleta. O S3 expande o quadro para 240 × 240 em faixas de oito linhas RGB565 (3.840 bytes). O quadro anterior, opcional, permite pular faixas idênticas. A barra lateral de 80 pixels é desenhada separadamente. O código pode liberar o quadro anterior antes de uma consulta HTTPS.

Em Clima, leia a mensagem junto com o valor. “RAM livre” informa os bytes livres antes de criar a tarefa. “Bloco RAM” informa o maior bloco disponível. A linha RAM mostra os dois valores ao vivo em KiB. Os limites continuam em 67.000 e 18.000 bytes, respectivamente. Para validar na placa, repita o teste com o mesmo perfil Bluetooth e confira também os jogos e as notícias.

## Diagnóstico de abertura HTTPS

O código 28674 (0x7002) indica que o cliente HTTP não conseguiu abrir a conexão. Nessa etapa ainda não há resposta HTTP. O display mostra o detalhe de transporte quando disponível. “Pre TLS” indica a memória livre e o maior bloco contíguo, em KiB, logo antes da abertura. Essa medida inclui a tarefa e o cliente HTTP, mas não o pico da negociação.

- Falha DNS ou Conexão TCP — compare o resultado em outra rede com internet.
- Certificado TLS — confira a data completa e a hora no relógio. A validação de certificados continua ativa.
- RAM no HTTPS — registre o valor e os dois números de “Pre TLS”.
- Tempo esgotado, Negociação TLS ou Abrir HTTPS — registre a mensagem e o valor exato para identificar a etapa.

O limite para abrir a conexão é de 12 segundos. A leitura volta ao prazo de 5,5 segundos. O leitor de dados só é alocado depois da resposta HTTP 200.
