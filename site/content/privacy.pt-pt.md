+++
title = "Privacidade"
description = "O que o Polar Pins guarda e o que envia."
+++

Esta página é uma tradução. Em caso de divergência face à [versão em inglês](@/privacy.md),
prevalece o texto em inglês.

O Polar Pins e este site são desenvolvidos por Vladimir Shylov (doravante «o autor»). Para qualquer
questão sobre os seus dados ou para pedir a eliminação de informações a seu respeito na posse do
autor, escreva para [support@polarpins.com](mailto:support@polarpins.com).

## O programa

O Polar Pins não envia quaisquer dados ao autor nem a terceiros. Não tem conta de utilizador,
telemetria nem publicidade, não procura atualizações e não inclui código que utilize a rede.

A versão instalada guarda no seu computador, dentro da sua conta do Windows, o seguinte:

- **O seu perfil**, em `%APPDATA%\PolarPins`: cópias das imagens adicionadas, a disposição das
  fotografias no ambiente de trabalho, as respetivas legendas e aspetos, bem como as suas
  definições. Os seus ficheiros originais nunca são modificados.
- **Um ficheiro de registo**, `PolarPins.log`, na pasta do perfil (e na pasta do programa até à
  versão 0.6.0). É reiniciado em cada arranque do Polar Pins e indica o que o programa fez e o que
  correu mal, com números, mas sem imagens, legendas nem nomes de ficheiros.
- **Uma entrada de arranque** na secção do seu utilizador no Registo do Windows, se ativar a opção
  «Iniciar com o Windows».

Por sua vez, a versão portátil guarda o perfil na pasta `Data`, ao lado do executável, e não cria
nenhuma entrada de arranque. Tenha presente que quem tiver acesso a essa pasta terá também acesso
às suas imagens.

A versão da Microsoft Store guarda o perfil e o ficheiro de registo na pasta que o Windows lhe
atribui para os respetivos dados, dentro de `%LOCALAPPDATA%\Packages`. Ao ativar
«Iniciar com o Windows», não escreve no Registo, ativando antes uma tarefa de arranque, que o
Windows mostra entre as aplicações de arranque, nas Definições e no Gestor de Tarefas, onde também
a pode desativar.

As cópias de segurança são gravadas apenas no ficheiro que escolher e contêm cópias das suas
imagens: proteja esse ficheiro com o mesmo cuidado dedicado às próprias fotografias.

Para remover tudo, desinstale o Polar Pins e elimine depois a pasta do perfil. Na versão portátil,
basta eliminar a pasta extraída. Ao desinstalar a versão da Microsoft Store, o Windows elimina
automaticamente o respetivo perfil e todas as fotografias nele contidas: crie previamente uma cópia
de segurança do perfil se as quiser preservar.

## A Microsoft Store

A versão da Microsoft Store é o mesmo programa e também nada envia. No entanto, a distribuição e as
atualizações são asseguradas pela Microsoft, e o Windows comunica à Microsoft dados de utilização e
de falha das aplicações da loja consoante as definições do sistema (secção
«Diagnóstico e comentários»). A
[declaração de privacidade da Microsoft](https://www.microsoft.com/privacy/privacystatement)
explica que dados são recolhidos e como são tratados.

Tal como acontece com qualquer aplicação da loja, a Microsoft mostra ao autor uma parte desses
dados:

- **Estatísticas**: número de aquisições, instalações, utilizadores ativos (com tempo de
  utilização) e desinstalações, discriminados por dia, país, tipo de dispositivo, versões do
  Windows e do Polar Pins, bem como por faixa etária e género indicados pelos utilizadores à
  Microsoft. Não são incluídos nomes nem endereços.
- **Falhas**: o ponto do programa onde ocorreu uma falha ou bloqueio, juntamente com a data, o
  país, a versão do Windows e o modelo do computador. Durante 30 dias, o autor pode também aceder
  ao relatório que o Windows gerou sobre a falha. O Windows só envia um relatório destes se o
  utilizador tiver optado por enviar dados de diagnóstico opcionais. O relatório pode conter parte
  do que o programa tinha em memória nesse momento, como o nome de um ficheiro ou parte de uma
  imagem. O autor elimina cada relatório assim que a falha é compreendida e, o mais tardar, ao fim
  de 30 dias.
- **Compras**: o pagamento é efetuado à Microsoft, que não transmite ao autor o seu nome nem os
  dados do cartão ou da conta. Em cada compra ou reembolso, o autor vê um identificador, a data, o
  preço e o imposto, o método de pagamento (cartão, PayPal ou outro), o país e, para efeitos
  fiscais, a região ou distrito, a localidade e o código postal.
- **Avaliações**: o que escreve sobre o Polar Pins na loja, que todos lá podem ler, com o nome que
  a loja mostra para si. O autor vê também o seu país, as suas versões do Windows e do Polar Pins e
  o tipo de computador em que escreveu a avaliação.

O autor utiliza estes elementos para encontrar falhas e perceber onde o Polar Pins é utilizado, não
os cedendo a ninguém.

## A janela de ajuda

As páginas e ilustrações da ajuda estão integradas no Polar Pins e são desenhadas pelo próprio
programa. A ajuda não efetua qualquer ligação de rede; as hiperligações externas abrem-se no seu
browser predefinido.

## Este site

Este site não utiliza cookies, não recorre a ferramentas de análise e não carrega recursos de sites
externos. O seu único script apresenta a hora e a data locais do seu computador na barra de tarefas
desenhada em duas páginas, sem enviar quaisquer dados. O alojamento é assegurado pela Amazon Web
Services, que trata o seu endereço IP para lhe enviar as páginas. Os registos de acesso do servidor
estão desativados.

## Correio eletrónico

As mensagens enviadas para [support@polarpins.com](mailto:support@polarpins.com) e para
[conduct@polarpins.com](mailto:conduct@polarpins.com), onde são comunicados problemas com a conduta
de outras pessoas, são recebidas pela Amazon Web Services e reencaminhadas para o autor. Uma cópia
é conservada no servidor durante 30 dias, sendo depois eliminada. O autor utiliza a sua mensagem
apenas para analisar o pedido e lhe responder.
