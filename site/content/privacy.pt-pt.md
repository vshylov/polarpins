+++
title = "Privacidade"
description = "Que dados o Polar Pins guarda no seu computador e política de privacidade."
+++

Esta página é uma tradução. Em caso de divergência face à [versão em inglês](@/privacy.md),
prevalece o texto em inglês.

O Polar Pins e este site são desenvolvidos por Vladimir Shylov (doravante «o autor»). Para qualquer
questão sobre os seus dados ou para pedir a eliminação de informações a seu respeito na posse do
autor, escreva para [support@polarpins.com](mailto:support@polarpins.com).

## O programa

O Polar Pins não envia quaisquer dados ao autor nem a terceiros. Não tem conta de utilizador,
telemetria nem publicidade, não procura atualizações na rede e não inclui código de ligação à
internet.

A versão instalada guarda no seu computador, dentro da sua conta do Windows, apenas o seguinte:

- **O seu perfil**, em `%APPDATA%\PolarPins`: cópias das imagens adicionadas, a disposição e o
  estilo das fotografias no ambiente de trabalho, bem como as suas definições. Os seus ficheiros
  originais nunca são modificados.
- **Um ficheiro de registo**, `PolarPins.log`, na pasta do perfil (e na pasta do programa até à
  versão 0.6.0). É reiniciado em cada arranque do Polar Pins e regista ações e códigos de erro, sem
  incluir imagens, legendas nem nomes de ficheiros.
- **Uma entrada de arranque** na secção do seu utilizador no Registo do Windows, apenas se ativar a
  opção «Iniciar com o Windows».

Por sua vez, a versão portátil guarda o perfil na pasta `Data`, ao lado do executável, e não altera
o Registo. Tenha presente que quem tiver acesso a essa pasta terá também acesso às suas imagens.

A edição da Microsoft Store guarda o perfil e o ficheiro de registo na pasta isolada de dados
atribuída pelo Windows em `%LOCALAPPDATA%\Packages`. Ao ativar «Iniciar com o Windows», não escreve
no Registo, ativando antes uma tarefa de arranque listada nas Definições do Windows e no Gestor de
Tarefas, onde pode ser desativada a qualquer momento.

As cópias de segurança são gravadas apenas no ficheiro que escolher e contêm cópias das suas
imagens: proteja esse ficheiro com o mesmo cuidado dedicado às próprias fotografias.

Para remover todos os vestígios da versão instalada, desinstale o Polar Pins e elimine depois a
pasta do perfil. Na versão portátil, basta eliminar a pasta extraída. Ao desinstalar a edição da
Microsoft Store, o Windows elimina automaticamente o respetivo perfil e todas as fotografias nele
contidas: crie previamente uma cópia de segurança se as quiser preservar.

## A Microsoft Store

A edição disponibilizada na Microsoft Store é exatamente o mesmo programa e também nada envia por
si só. No entanto, a distribuição e as atualizações são asseguradas pela Microsoft, e o Windows
comunica à Microsoft dados de utilização e de falha das aplicações da loja consoante as definições
do sistema (secção «Diagnóstico e comentários»). A
[declaração de privacidade da Microsoft](https://www.microsoft.com/privacy/privacystatement)
explica que dados são recolhidos e como são tratados.

Tal como acontece com qualquer aplicação da loja, a Microsoft apresenta ao autor dados agregados:

- **Estatísticas**: número de aquisições, instalações, utilizadores ativos (com tempo de
  utilização) e desinstalações, discriminados por dia, país, tipo de dispositivo, versões do
  Windows e do Polar Pins, bem como por faixa etária e género indicados pelos utilizadores à
  Microsoft. Não são incluídos nomes nem moradas.
- **Relatórios de falha**: o ponto do programa onde ocorreu uma falha ou bloqueio, juntamente com a
  data, o país, a versão do Windows e o modelo do computador. Durante 30 dias, o autor pode também
  aceder ao relatório técnico gerado pelo Windows — enviado apenas se tiver autorizado a partilha
  de dados de diagnóstico opcionais. Esse relatório pode conter fragmentos presentes em memória no
  momento do incidente, como um nome de ficheiro ou parte de uma imagem. O autor elimina o
  relatório assim que a causa é apurada e, o mais tardar, ao fim de 30 dias.
- **Compras**: o pagamento é efetuado à Microsoft, que não transmite ao autor o seu nome nem os
  dados do cartão ou da conta. Em cada compra ou reembolso, o autor vê apenas um identificador, a
  data, o preço e o imposto, o método de pagamento (cartão, PayPal ou outro), o país e, para
  efeitos fiscais, a região ou distrito, a localidade e o código postal.
- **Avaliações**: o texto público escrito na loja sob o nome apresentado no seu perfil, acompanhado
  do país, das versões do Windows e do Polar Pins e do tipo de computador utilizado.

O autor utiliza estes elementos exclusivamente para corrigir falhas e perceber onde o Polar Pins é
utilizado, não os cedendo a ninguém.

## A janela de ajuda

As páginas e ilustrações da ajuda estão integradas no Polar Pins e são desenhadas pelo próprio
programa. A ajuda não efetua qualquer ligação de rede; as hiperligações externas abrem no seu
browser predefinido.

## Este site

Este site não utiliza cookies, não recorre a ferramentas de análise e não carrega recursos de sites
externos. O seu único script apresenta a hora e a data locais do seu computador na barra de tarefas
desenhada em duas páginas, sem enviar quaisquer dados. O alojamento é assegurado pela Amazon Web
Services, que trata tecnicamente o seu endereço IP apenas para lhe enviar as páginas. Os registos
de acesso do servidor estão desativados.

## Correio eletrónico

As mensagens enviadas para [support@polarpins.com](mailto:support@polarpins.com) e as participações
de conduta remetidas para [conduct@polarpins.com](mailto:conduct@polarpins.com) são recebidas pela
Amazon Web Services e reencaminhadas para o autor. Uma cópia é conservada no servidor durante 30
dias, sendo depois eliminada automaticamente. O autor utiliza a sua mensagem apenas para analisar o
pedido e lhe responder.
