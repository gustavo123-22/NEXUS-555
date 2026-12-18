# NEXUS para Xbox 360 — guia de build e teste

## O que é este projeto

NEXUS é uma personalização da interface do **Tube360 Ultra**, um cliente comunitário nativo para Xbox 360. O ZIP de origem recebido não contém o código oficial do YouTube e não é uma cópia do aplicativo oficial. A base possui licença MIT; os arquivos `LICENSE`, `THIRD_PARTY.md` e os avisos de dependências foram mantidos.

A interface NEXUS foi desenhada para 1280×720 e usa as primitivas gráficas existentes no cliente, sem depender de um navegador web:

- símbolo redondo violeta com dois olhos e wordmark NEXUS;
- campo de pesquisa e relógio na barra superior;
- fundo escuro com faixas diagonais roxas;
- realce violeta no menu lateral e nos cartões;
- itens Início, Explorar, Shorts, Inscrições, Biblioteca e Configurações, preservando também Progresso, Música e Sair que já existiam na base;
- títulos de prateleira “Recomendados para você” e “Em alta agora”;
- ícone, banner, capa e fundo NEXUS para Aurora.

O conteúdo dos cartões continua vindo do feed/API que já existia na base. “Em alta agora” é um título visual aplicado à segunda fileira do feed disponível; não é, neste estágio, uma segunda consulta independente a um endpoint de tendências. O campo de pesquisa é parte do cabeçalho; a pesquisa real continua sendo aberta pelo botão **Y** do controle. “Shorts” abre uma pesquisa por Shorts, não uma aba de Shorts com endpoint separado.

## O que este ZIP contém

Este é um pacote de **código-fonte**, não um XEX já compilado. O build de Xbox depende de toolchain externa: XSDK, GCC PowerPC do XSDK, vulkan4xenon e SDL-xenon. Essas dependências não são copiadas para este ZIP. O workflow de GitHub Actions abaixo usa a imagem de build fixada no repositório para tentar gerar os binários.

O compilador ainda gera internamente `client/build-x360/tube360.xex`, mas o empacotador distribui o app como `Nexus.xex`; o lançador continua se chamando `default.xex`. O pacote de instalação fica na pasta `NEXUS/`.

**Atenção ao Title ID:** por compatibilidade com a base, este primeiro build ainda usa o Title ID `0x58545542` (58545542). Isso significa que o Aurora pode tratar NEXUS e a instalação Tube360 anterior como o mesmo título. Faça backup da pasta antiga e não conte com instalação lado a lado. Um Title ID próprio deve ser criado numa etapa separada, atualizando também os metadados, os assets e as rotinas de instalação.

## Gerar o XEX pelo telefone usando GitHub Actions

1. Baixe `NEXUS-Xbox360-Source.zip` e crie um repositório GitHub novo, por exemplo `NEXUS-Xbox360`.
2. Envie o ZIP para a raiz do repositório usando **Add file → Upload files**.
3. Abra o repositório num Codespace. No terminal, extraia o ZIP e coloque o conteúdo da pasta-fonte na raiz do repositório. Exemplo, caso o upload tenha ficado com esse nome:

   ```bash
   unzip -o NEXUS-Xbox360-Source.zip
   cp -a NEXUS-Xbox360-Source/. .
   rm -rf NEXUS-Xbox360-Source
   rm -f NEXUS-Xbox360-Source.zip
   git add -A
   git commit -m "Add NEXUS Xbox 360 source"
   git push
   ```

   Se o ZIP foi extraído para uma pasta com outro nome, ajuste apenas o caminho usado no `cp -a`.

4. No GitHub, abra **Actions → NEXUS Xbox 360 test build → Run workflow**. O workflow compila o cliente para PC para executar os checks, prepara o build XSDK para Xbox 360, gera os XEX e cria os pacotes.
5. Quando a execução terminar com sucesso, abra a execução e baixe o artefato **NEXUS-Xbox360-test** em *Artifacts*. Dentro dele estarão `Nexus.xex`, `Nexus.xex.sha256` e o ZIP de instalação `tube360-v0.4.0-nexus.2-xbox360.zip` (além do `.7z` e outros arquivos de verificação, se a etapa de empacotamento concluir).
6. Extraia o ZIP de instalação no armazenamento do Xbox e abra **`NEXUS/default.xex`** pelo Aurora. Mantenha `default.xex`, `Nexus.xex`, as fontes e os outros arquivos da pasta juntos. Faça backup antes de substituir uma instalação existente.

O workflow pode falhar se a imagem de build não estiver mais disponível, se uma dependência externa mudar ou se houver erro de compilação. Nesse caso, abra a etapa vermelha no GitHub Actions e copie o primeiro erro completo, incluindo o nome do arquivo e a linha. Não use um XEX antigo como se fosse o novo build.

## Build manual com XSDK

Use um computador Linux com as dependências instaladas. No terminal, configure os caminhos do seu ambiente:

```bash
export XSDK_DIR="$HOME/src/xsdk"
export V4X_DIR="$HOME/src/vulkan4xenon"
export SDL3_XENON_DIR="$HOME/src/SDL-xenon/build-xsdk"
export XSDK_TOOLCHAIN="$HOME/xsdk-gcc"
export APP_NAME=NEXUS
export TUBE360_VERSION=0.4.0-nexus.2
export TUBE360_BUILD_ID=1
JOBS=2 tools/build-xbox.sh
python3 tools/package-xbox.py --version "$TUBE360_VERSION" --app-name NEXUS --output-dir out
```

Consulte também [`docs/BUILD.md`](docs/BUILD.md) para a lista completa de dependências e o build desktop. `tools/build-xbox.sh` chama o XSDK, prepara as cópias de trabalho do SDK/Vulkan e executa o CMake para Xbox.

## Serviços herdados e limitações

- Feed, autenticação, miniaturas, busca, histórico, player e integrações online são herdados do cliente comunitário e continuam sujeitos à disponibilidade dos serviços e às mudanças do YouTube. NEXUS não hospeda os vídeos.
- O atualizador automático de **binários do aplicativo** foi desligado nesta personalização para evitar que uma versão Tube360 sobrescreva a interface NEXUS. As regras remotas necessárias ao cliente continuam usando a origem upstream da base.
- Para reativar atualização automática do aplicativo, será necessário hospedar o manifesto/arquivo de histórico e assinar os arquivos com uma chave privada NEXUS que não está incluída neste ZIP. Nunca publique uma chave privada.
- Para instalações novas, os relatórios de diagnóstico começam desligados. Uma instalação que reutilize configurações antigas pode manter a escolha anterior; confira **Configurações → Relatórios de erro** antes de usar.
- Nenhum teste num Xbox 360 físico foi executado durante a criação deste pacote. A compilação do GitHub Actions e o teste real no console são etapas distintas.

## Créditos e licença

NEXUS é uma modificação visual do código comunitário recebido, não uma alegação de autoria do cliente-base nem afiliação com YouTube/Google. Preserve `LICENSE`, `THIRD_PARTY.md` e todos os avisos existentes ao modificar ou redistribuir o projeto. Consulte também `DISCLAIMER.md`.
