+++
title = "Privacidade"
description = "O que o Polar Pins guarda e o que envia."
+++

Esta página é uma tradução. Se diferir da [página em inglês](@/privacy.md), é a página em inglês
que conta.

Vladimir Shylov faz o Polar Pins e este site, e é o autor de que esta página fala. Para questões
sobre os seus dados, ou para que seja eliminado algo que o autor tenha sobre si, escreva para
[support@polarpins.com](mailto:support@polarpins.com).

## O programa

O Polar Pins não envia nada ao seu autor nem a mais ninguém. Não tem conta, telemetria nem
publicidade, não procura atualizações e não tem código que utilize a rede.

O programa instalado guarda o seguinte no seu computador, na sua conta do Windows:

- **O seu perfil**, em `%APPDATA%\PolarPins`: cópias das imagens que adiciona, os lugares das
  fotografias no ambiente de trabalho e as suas definições. Os seus ficheiros originais nunca são
  alterados.
- **Um ficheiro de registo**, `PolarPins.log`, na pasta do seu perfil e, até à versão 0.6.0, na do
  programa. Recomeça do zero sempre que o Polar Pins é iniciado. Indica o que o programa fez e o
  que correu mal, com números, mas sem imagens, legendas nem nomes de ficheiros.
- **Uma entrada de arranque** na sua parte do Registo do Windows, se ativar «Iniciar com o
  Windows».

Já a cópia portátil guarda o perfil na pasta `Data`, ao lado do programa, e não cria nenhuma
entrada de arranque. Quem tiver essa pasta tem as suas imagens.

A cópia da Microsoft Store guarda o perfil, com o ficheiro de registo, na pasta que o Windows lhe
dá para os respetivos dados, dentro de `%LOCALAPPDATA%\Packages`. Para «Iniciar com o Windows», não
cria nenhuma entrada no Registo. Ativa uma tarefa de arranque, que o Windows mostra entre as
aplicações de arranque, nas Definições e no Gestor de Tarefas, onde também a pode desativar.

Uma cópia de segurança vai apenas para o ficheiro que escolher e contém as suas imagens. Guarde-a
com o mesmo cuidado que as próprias imagens.

Para remover tudo, desinstale o Polar Pins e, depois, elimine a pasta do seu perfil. No caso da
cópia portátil, elimine a pasta para onde a extraiu. Quando desinstala a cópia da Microsoft Store,
o Windows elimina o perfil juntamente com ela e, portanto, as fotografias que ele contém: se as
quiser manter, faça antes uma cópia de segurança do perfil.

## A Microsoft Store

A cópia da Microsoft Store é o mesmo programa e também não envia nada. Mas é a Microsoft que a
fornece, tal como as respetivas atualizações, e o Windows comunica à Microsoft como são utilizadas
as aplicações da Store e quando falham, na medida em que as definições do Windows o permitam: veja
aí «Diagnóstico e comentários». A
[declaração de privacidade da Microsoft](https://www.microsoft.com/privacy/privacystatement) indica
o que a Microsoft recolhe e o que faz com isso.

A Microsoft mostra ao autor uma parte disso, como faz para todas as aplicações da Store:

- **Números**: quantas pessoas obtiveram o Polar Pins, quantas o instalaram, quantas o utilizam e
  durante quanto tempo, e quantas o desinstalaram. Vêm separados por dia, país, tipo de dispositivo
  e versão do Windows e do Polar Pins, e pela faixa etária e pelo género que as pessoas indicaram
  à Microsoft. Não trazem nenhum nome nem nenhum endereço.
- **Falhas**: em que ponto o programa falhou ou deixou de responder, com o dia, o país, a versão
  do Windows e o modelo do computador. Durante 30 dias, o autor pode também obter o relatório que
  o Windows fez da falha. O Windows só envia um relatório destes se tiver optado por enviar dados
  de diagnóstico opcionais. O relatório pode conter parte do que o programa tinha na memória nesse
  momento, como o nome de um ficheiro ou uma parte de uma imagem. O autor elimina um relatório
  assim que a falha é compreendida e, o mais tardar, ao fim de 30 dias.
- **Compras**: é à Microsoft que paga, e ela não dá ao autor o seu nome nem os dados do seu cartão
  ou da sua conta. Para cada compra e cada reembolso, o autor vê um número, a data, o preço e o
  imposto, se foi pago com cartão, com PayPal ou de outra forma, e o país e, para o imposto, o
  estado, a cidade e o código postal.
- **Críticas**: o que escreve sobre o Polar Pins na Store, que todos lá podem ler, com o nome que
  a Store mostra para si. O autor vê também o seu país, as suas versões do Windows e do Polar Pins
  e em que tipo de computador o escreveu.

O autor utiliza isto para encontrar erros e para ver onde o Polar Pins é utilizado, e não o dá a
ninguém.

## A janela de ajuda

As páginas da ajuda e as respetivas imagens estão incorporadas no Polar Pins, e é o próprio
programa que as desenha. A ajuda não se liga a nada. As ligações para outros sites abrem-se no seu
browser.

## Este site

Este site não utiliza cookies, não tem ferramentas de análise e não carrega nada de outros sites.
O único script do site mostra a hora e a data do seu computador na barra de tarefas que duas das
páginas desenham, e não envia nada. O site está alojado na Amazon Web Services, que trata o seu
endereço IP para lhe enviar as páginas. Os registos de acesso do site estão desativados.

## Correio eletrónico

As mensagens enviadas para [support@polarpins.com](mailto:support@polarpins.com) e para
[conduct@polarpins.com](mailto:conduct@polarpins.com), onde são comunicados problemas com a conduta
de outras pessoas, são recebidas pela Amazon Web Services e reencaminhadas para o autor. Fica lá
guardada uma cópia durante 30 dias, que depois é eliminada. O autor utiliza a sua mensagem para lhe
responder e para analisar o que escreve, e para mais nada.
