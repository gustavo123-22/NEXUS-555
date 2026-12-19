# A/B local do shader single-sample (1080p → 720p)

## Alteração

`client/shaders/video.frag` usa uma única chamada `texture()` para a luma em vez de quatro chamadas deslocadas quando reduz uma fonte 1080p para a saída 720p. As amostras de Cb e Cr permanecem. Nesse caminho, o shader passa de seis chamadas de amostragem por pixel de saída para três. A implementação é própria do NEXUS; nenhum código ou arquivo do NewTube foi copiado.

## Reprodução no PC

O teste usou um MP4 sintético multiplexado H.264/AAC, 1920×1080 a 30 fps, saída 1280×720 e o mesmo player/configuração nas duas variantes. Foram feitas três repetições alternadas por variante, com 12 segundos de medição após 2 segundos de aquecimento, sem atraso artificial de renderização. A única diferença entre os binários do A/B foi o shader. O renderer Vulkan offscreen era llvmpipe, executado por software no PC.
O ajuste de buffer permaneceu idêntico nas duas variantes para isolar o efeito do shader.

| Mediana das três repetições | Filtro de quatro amostras de luma | Single-sample |
|---|---:|---:|
| FPS | 20,567 | 27,338 |
| Quadros perdidos | 116 | 31 |
| A/V p95 | 74,50 ms | 56,54 ms |
| Intervalo de apresentação p95 | 58 ms | 57 ms |
| Tempo do primeiro quadro | 596 ms | 649 ms |

A variante single-sample ganhou 6,771 fps, perdeu 85 quadros a menos e reduziu o A/V p95 em 17,96 ms. O primeiro quadro, porém, demorou 53 ms a mais; o p95 do intervalo de apresentação mudou apenas 1 ms.

## Comparação visual

Um quadro do mesmo clipe, extraído em torno de 7 segundos e renderizado a 720p, foi comparado. Entre filtro e shader single-sample, PSNR foi 45,073 dB e SSIM 0,993731. Contra uma referência Lanczos, o filtro marcou PSNR 32,727 dB / SSIM 0,978893; single-sample, PSNR 32,705 dB / SSIM 0,981484. A imagem single-sample coincide com o controle bilinear nesse quadro. Isso é uma métrica de um quadro, não uma avaliação visual completa de todo o movimento ou de toda mídia.

## Limites

O ensaio é somente no PC com renderer llvmpipe; esses FPS não estimam o desempenho no Xenos do Xbox 360. A candidata ainda não atinge o gate local F40: 27,338 fps fica abaixo de 29,5 fps, houve 31 perdas e A/V p95 de 56,54 ms excede 50 ms. Portanto, o ganho medido não demonstra que a reprodução esteja plenamente fluida.

A build desktop normal com F40 desligado compilou, mas não houve compilação nem teste em console físico. O build Xbox parou em `tools/build-xbox.sh:13` porque `XSDK_DIR` não está configurado; o ambiente também não tem `build.env`, toolchain Xbox compilado, `vulkan4xenon` compilado ou configuração SDL-Xenon. Não há XEX do NEXUS produzido ou validado neste ensaio.
