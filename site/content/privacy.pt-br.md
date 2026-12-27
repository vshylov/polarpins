+++
title = "Privacidade"
description = "O que o Polar Pins guarda e o que ele envia."
+++

Esta página é uma tradução. Se ela divergir da [página em inglês](@/privacy.md), prevalece a página
em inglês.

Vladimir Shylov faz o Polar Pins e este site e é o autor de quem esta página fala. Para fazer
perguntas sobre os seus dados, ou para pedir a exclusão de algo que o autor tenha sobre você,
escreva para [support@polarpins.com](mailto:support@polarpins.com).

## O programa

O Polar Pins não envia nada ao autor nem a mais ninguém. Ele não tem conta, telemetria nem
anúncios, não verifica se há atualizações e não tem nenhum código que use a rede.

O programa instalado guarda o seguinte no seu computador, na sua conta do Windows:

- **Seu perfil**, em `%APPDATA%\PolarPins`: cópias das imagens que você adiciona, a posição das
  fotos na área de trabalho e as suas configurações. Seus arquivos originais nunca são alterados.
- **Um arquivo de log**, `PolarPins.log`, na pasta do seu perfil e, até a versão 0.6.0, na pasta do
  programa. Ele é recomeçado toda vez que o Polar Pins é iniciado. Ele diz o que o programa fez e o
  que deu errado, com números, mas sem imagens, legendas nem nomes de arquivos.
- **Uma entrada de inicialização** na sua parte do Registro do Windows, se você ativar “Iniciar com
  o Windows”.

Já a cópia portátil guarda o perfil na pasta `Data`, ao lado do programa, e não cria nenhuma entrada
de inicialização. Quem tem essa pasta tem as suas imagens.

A cópia da Microsoft Store guarda o perfil, com o log, na pasta que o Windows dá a ela para os dados
dela, dentro de `%LOCALAPPDATA%\Packages`. Para “Iniciar com o Windows”, ela não cria nenhuma
entrada no Registro. Ela ativa uma tarefa de inicialização, que o Windows lista entre os aplicativos
de inicialização, nas Configurações e no Gerenciador de Tarefas, onde você também pode desativá-la.

Um backup vai somente para o arquivo que você escolher e contém as suas imagens. Mantenha-o tão
seguro quanto as próprias imagens.

Para remover tudo, desinstale o Polar Pins e depois exclua a pasta do seu perfil. No caso da cópia
portátil, exclua a pasta em que você a extraiu. Quando você desinstala a cópia da Microsoft Store, o
Windows exclui junto o perfil dela e, com ele, as fotos que estão nele: faça antes o backup do
perfil se quiser mantê-las.

## A Microsoft Store

A cópia da Microsoft Store é o mesmo programa e também não envia nada. Mas é a Microsoft que a
entrega, assim como as atualizações dela, e o Windows informa à Microsoft como os aplicativos da
Store são usados e quando falham, até onde as configurações dele permitem: consulte “Diagnóstico e
comentários” nelas. A
[Política de Privacidade da Microsoft](https://www.microsoft.com/privacy/privacystatement) diz o que
a Microsoft coleta e o que faz com isso.

A Microsoft mostra ao autor uma parte disso, como faz com todos os aplicativos da Store:

- **Números**: quantas pessoas obtiveram o Polar Pins, quantas o instalaram, quantas o usam e por
  quanto tempo, e quantas o desinstalaram. Eles vêm por dia, país, tipo de dispositivo e versão do
  Windows e do Polar Pins, e pela faixa etária e pelo gênero que as pessoas informaram à Microsoft.
  Nenhum nome e nenhum endereço vem com eles.
- **Falhas**: em que ponto do programa ele parou de funcionar ou deixou de responder, com o dia, o
  país, a versão do Windows e o modelo do computador. Durante 30 dias, o autor também pode obter o
  relatório que o Windows fez da falha. O Windows só envia esse relatório se você tiver optado por
  enviar dados de diagnóstico opcionais. Ele pode conter parte do que o programa tinha na memória
  naquele momento, como o nome de um arquivo ou uma parte de uma imagem. O autor exclui um relatório
  assim que a falha é compreendida e, no máximo, depois de 30 dias.
- **Compras**: você paga à Microsoft, e ela não dá ao autor o seu nome nem os dados do seu cartão ou
  da sua conta. Para cada compra e cada reembolso, o autor vê um número, a data, o preço e o
  imposto, se o pagamento foi feito com cartão, PayPal ou de outra forma, e o país e, para o
  imposto, o estado, a cidade e o código postal.
- **Avaliações**: o que você escreve sobre o Polar Pins na Store, que todos podem ler lá, com o nome
  que a Store exibe como seu. O autor também vê o seu país, as suas versões do Windows e do Polar
  Pins e em que tipo de computador você escreveu a avaliação.

O autor usa essas informações para encontrar defeitos e para ver onde o Polar Pins é usado, e não
as fornece a ninguém.

## A janela de ajuda

As páginas da ajuda e as imagens delas estão incorporadas ao Polar Pins, e é o próprio programa que
as desenha. A ajuda não se conecta a nada. Os links para outros sites abrem no seu navegador.

## Este site

Este site não grava cookies, não tem ferramentas de análise de acessos e não carrega nada de outros
sites. O único script dele mostra a hora e a data do seu computador na barra de tarefas que duas das
páginas dele desenham, e não envia nada. O site está hospedado na Amazon Web Services, que processa
o seu endereço IP para enviar as páginas a você. Os logs de acesso do site estão desativados.

## E-mail

As mensagens enviadas para [support@polarpins.com](mailto:support@polarpins.com) e para
[conduct@polarpins.com](mailto:conduct@polarpins.com), endereço em que são relatados problemas com a
conduta de outras pessoas, são recebidas pela Amazon Web Services e encaminhadas ao autor. Uma cópia
fica guardada lá por 30 dias e depois é excluída. O autor usa a sua mensagem para responder a você e
para examinar o que você escreveu, e para mais nada.
