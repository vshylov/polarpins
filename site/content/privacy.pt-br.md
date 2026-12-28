+++
title = "Privacidade"
description = "O que o Polar Pins guarda e o que ele envia."
+++

Esta página é uma tradução. Em caso de divergência com a [versão em inglês](@/privacy.md),
prevalece o texto em inglês.

O Polar Pins e este site são desenvolvidos por Vladimir Shylov (doravante “o autor”). Em caso de
dúvidas sobre seus dados ou para solicitar a exclusão de qualquer informação sua em posse do autor,
escreva para [support@polarpins.com](mailto:support@polarpins.com).

## O programa

O Polar Pins não envia dados ao autor nem a terceiros. Não tem conta nem telemetria, não exibe
anúncios, não procura atualizações na internet e não possui código de rede.

A versão instalada grava o seguinte no seu computador, dentro da sua conta do Windows:

- **Seu perfil**, em `%APPDATA%\PolarPins`: cópias das imagens adicionadas, posição das fotos na
  área de trabalho, legendas e aparência delas, e suas configurações. Seus arquivos originais nunca
  são alterados.
- **Um arquivo de log**, `PolarPins.log`, na pasta do perfil (e na pasta do programa até a versão
  0.6.0). Ele é recriado a cada abertura do Polar Pins e diz o que o programa fez e o que deu
  errado, com números, mas sem imagens, legendas nem nomes de arquivos.
- **Uma entrada de inicialização** na área do seu usuário no Registro do Windows, se você ativar
  “Iniciar com o Windows”.

Já a versão portátil mantém o perfil na pasta `Data`, ao lado do executável, e não cria nenhuma
entrada de inicialização. Lembre-se de que qualquer pessoa com acesso a essa pasta terá acesso às
suas imagens.

A versão da Microsoft Store guarda o perfil e o log na pasta que o Windows reserva para os dados
dela, dentro de `%LOCALAPPDATA%\Packages`. Para “Iniciar com o Windows”, ela não cria nenhuma
entrada no Registro: ativa uma tarefa de inicialização, que o Windows lista entre os aplicativos de
inicialização, nas Configurações e no Gerenciador de Tarefas, onde você também pode desativá-la.

Os backups são salvos exclusivamente no arquivo que você escolher e contêm cópias das suas imagens:
proteja esse arquivo com o mesmo cuidado dedicado às suas fotos.

Para remover tudo, desinstale o Polar Pins e exclua em seguida a pasta do perfil. Na versão
portátil, basta apagar a pasta em que você a extraiu. Ao desinstalar a versão da Microsoft Store, o
Windows remove automaticamente o perfil correspondente e todas as fotos nele guardadas: faça um
backup antes caso deseje preservá-las.

## A Microsoft Store

A versão distribuída pela Microsoft Store é o mesmo programa e também não transmite nada. Contudo,
a entrega e as atualizações ficam a cargo da Microsoft, e o Windows envia à Microsoft dados de uso
e falhas de aplicativos da loja conforme permitido nas configurações do sistema (seção “Diagnóstico
e comentários”). A
[Política de Privacidade da Microsoft](https://www.microsoft.com/privacy/privacystatement) detalha
quais informações são coletadas e como são tratadas.

A Microsoft mostra ao autor uma parte disso, como faz com qualquer aplicativo da loja:

- **Estatísticas**: total de aquisições, instalações, usuários ativos (com tempo de uso) e
  desinstalações, agrupados por dia, país, categoria de dispositivo, versões do Windows e do Polar
  Pins, além de faixa etária e gênero informados pelos usuários à Microsoft. Nenhum nome ou
  endereço acompanha esses números.
- **Relatórios de falha**: o ponto do código em que ocorreu um travamento ou fechamento inesperado,
  com data, país, versão do Windows e modelo do computador. Por até 30 dias, o autor também pode
  acessar o relatório de falha gerado pelo Windows — enviado apenas se você optou por compartilhar
  dados de diagnóstico opcionais. Esse relatório pode conter parte do que o programa tinha na
  memória naquele momento, como o nome de um arquivo ou parte de uma imagem. O autor exclui um
  relatório assim que a falha é compreendida e, no máximo, depois de 30 dias.
- **Compras**: o pagamento é processado pela Microsoft, que não informa ao autor seu nome nem dados
  de cartão ou conta. Em cada compra ou reembolso, o autor vê um identificador, data, valor e
  impostos, forma de pagamento (cartão, PayPal etc.), país e, para fins fiscais, estado, cidade e
  CEP.
- **Avaliações**: o que você escreve sobre o Polar Pins na loja, onde todos podem ler, sob seu nome
  de exibição. O autor também vê seu país, suas versões do Windows e do Polar Pins e o tipo de
  computador em que você escreveu a avaliação.

O autor utiliza esses dados para encontrar defeitos e entender onde o Polar Pins é usado, sem
repassá-los a ninguém.

## A janela de ajuda

As páginas e ilustrações da ajuda vêm embutidas no Polar Pins e são desenhadas pelo próprio
programa. A ajuda não faz conexões de rede; links externos abrem no seu navegador padrão.

## Este site

Este site não usa cookies, não possui ferramentas de análise de tráfego e não carrega conteúdo de
terceiros. Seu único script exibe a hora e a data locais do seu dispositivo na barra de tarefas
ilustrada em duas páginas, sem enviar nenhuma informação. A hospedagem fica na Amazon Web Services,
que processa seu endereço IP para entregar as páginas a você. Os logs de acesso do servidor estão
desativados.

## E-mail

Mensagens enviadas para [support@polarpins.com](mailto:support@polarpins.com) e relatos de
problemas com a conduta de outras pessoas enviados a
[conduct@polarpins.com](mailto:conduct@polarpins.com) são recebidos pela Amazon Web Services e
redirecionados ao autor. Uma cópia permanece armazenada no servidor por 30 dias antes de ser
excluída automaticamente. Suas mensagens são usadas apenas para analisar sua solicitação e
responder a você.
