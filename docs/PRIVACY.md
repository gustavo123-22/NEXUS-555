# Error reports / Relatórios de erro / Informes de errores

## English

NEXUS includes error-reporting support inherited from its community base. In this
NEXUS package, reports are **off by default**. You can enable or disable them in
**Settings → Error reports**, or create an empty `no-error-reports.txt` file next
to `default.xex` to keep them off.

**When:** a report is sent only after a crash, hang, failed start or sudden power
loss. A normal exit sends nothing. On the next launch, `default.xex` attempts to
send one report before it opens the app.

**What is sent:** app version and build, console model/board as already known by
the boot logs, the last screen, the error or last startup checkpoint, a category
(`crash`, `startup`, `network`, `youtube` or `other`), up to about 300 recent log
lines, and a random installation ID created by the app (not taken from the
hardware). Before sending, the app removes IPv4/IPv6 addresses, video IDs, long
identifiers, and whole lines that mention accounts, logins, searches, tokens,
cookies, Cast/Nest devices, Wi-Fi, e-mail or user folders. It never reads your
account, history, library or Cast files.

**Where it goes:** reports use the configured upstream endpoint
`https://tube360-rank.tube360ultra.workers.dev/v1/report`. This service is separate
from NEXUS and is not operated by the NEXUS project. The original community
project does not receive the reports. Uploads are limited to 64 KiB; the service
accepts at most 5 reports a day per installation and deletes them after 90 days.
Only the upstream service maintainer can read them.

**Receipt code:** after a report is accepted, the console shows a `T360-…` code
for a few seconds. Paste it in an
[issue](https://github.com/samueljoseramosgomez/tube360-ultra/issues) so the
report can be found.

If the network is down, the sanitized report waits in `error-report.json` beside
the app and is retried on the next launch. Reports are sent by `default.xex`.

## Português

O NEXUS inclui o envio de relatórios de erro herdado da base comunitária. Neste
pacote NEXUS, os relatórios vêm **desligados por padrão**. Você pode ativar ou
desativar em **Configurações → Relatórios de erro**. Para mantê-los desligados,
crie um `no-error-reports.txt` vazio junto do `default.xex`.

O relatório só é enviado depois de uma falha, travamento, início com erro ou queda
de energia, na próxima abertura; sair normalmente não envia nada. Contém versão,
modelo do console, última tela, erro, categoria, até ~300 linhas de log e um ID
aleatório da instalação. Antes de enviar, o app remove IPs, IDs de vídeo e linhas
com conta, login, buscas, tokens, cookies, Cast/Nest, Wi-Fi, e-mail ou pastas do
usuário. O app não lê sua conta, histórico, biblioteca ou arquivos Cast.

Os relatórios usam o endpoint upstream configurado
`https://tube360-rank.tube360ultra.workers.dev/v1/report`. Esse serviço é separado
do NEXUS e não é operado pelo projeto NEXUS. O projeto comunitário original não
recebe os relatórios. O envio é limitado a 64 KiB; o serviço aceita no máximo 5
por dia por instalação e os apaga após 90 dias. Só o responsável pelo serviço
upstream pode lê-los.

Após o recebimento, o console mostra por alguns segundos um código `T360-…` para
localizar o relatório em um
[issue](https://github.com/samueljoseramosgomez/tube360-ultra/issues). Se a rede
estiver indisponível, o relatório limpo fica em `error-report.json` ao lado do app
e é tentado novamente na próxima abertura. O envio é feito pelo `default.xex`.

## Español

NEXUS incluye soporte de informes de errores heredado de su base comunitaria. En
este paquete NEXUS, los informes vienen **desactivados por defecto**. Puedes
activarlos o desactivarlos en **Configuración → Informes de errores**. Para
mantenerlos apagados, crea un `no-error-reports.txt` vacío junto a `default.xex`.

Solo se envían después de un fallo, cuelgue, arranque con error o corte de luz,
la siguiente vez que abres la app; una salida normal no envía nada. Incluyen
versión, modelo de consola, última pantalla, error, categoría, hasta ~300 líneas
del registro y un ID aleatorio de la instalación. Antes de enviarlos, la app
borra IPs, IDs de video y líneas que mencionan cuenta, inicio de sesión, búsquedas,
tokens, cookies, Cast/Nest, Wi-Fi, correo o carpetas del usuario. La app no lee tu
cuenta, historial, biblioteca ni archivos Cast.

Los informes usan el endpoint upstream configurado
`https://tube360-rank.tube360ultra.workers.dev/v1/report`. Este servicio está
separado de NEXUS y no lo opera el proyecto NEXUS. El proyecto comunitario
original no recibe los informes. El envío se limita a 64 KiB; el servicio acepta
como máximo 5 al día por instalación y los borra después de 90 días. Solo puede
leerlos el responsable del servicio upstream.

Tras la aceptación, la consola muestra unos segundos un código `T360-…` para
localizar el informe en un
[issue](https://github.com/samueljoseramosgomez/tube360-ultra/issues). Si la red
no está disponible, el informe limpio queda en `error-report.json` junto a la app
y se vuelve a intentar en el siguiente inicio. Los informes los envía `default.xex`.
