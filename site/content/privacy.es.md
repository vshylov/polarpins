+++
title = "Privacidad"
description = "Qué guarda Polar Pins y qué envía."
+++

Esta página es una traducción. Si difiere de la [página en inglés](@/privacy.md), prevalece la
página en inglés.

Vladimir Shylov hace Polar Pins y este sitio, y es el autor del que habla esta página. Si tiene
preguntas sobre sus datos, o quiere que se elimine algo que el autor tenga de usted, escriba a
[support@polarpins.com](mailto:support@polarpins.com).

## El programa

Polar Pins no envía nada a su autor ni a nadie más. No tiene cuentas, telemetría ni publicidad, no
busca actualizaciones y no tiene código que use la red.

El programa instalado guarda esto en su equipo, en su cuenta de Windows:

- **Su perfil**, en `%APPDATA%\PolarPins`: copias de las imágenes que usted agrega, la posición de
  las fotos en el escritorio y su configuración. Sus archivos originales nunca se modifican.
- **Un archivo de registro**, `PolarPins.log`, en la carpeta de su perfil y, hasta la versión
  0.6.0, en la del programa. Se empieza de nuevo cada vez que se inicia Polar Pins. Dice lo que
  hizo el programa y lo que salió mal, con números, pero sin imágenes, leyendas ni nombres de
  archivos.
- **Una entrada de inicio automático** en su parte del Registro de Windows, si activa «Iniciar con
  Windows».

En cambio, la copia portátil guarda el perfil en la carpeta `Data`, junto al programa, y no crea
ninguna entrada de inicio automático. Quien tenga esa carpeta tiene sus imágenes.

La copia de Microsoft Store guarda el perfil, con el archivo de registro, en la carpeta que Windows
le da para sus datos, dentro de `%LOCALAPPDATA%\Packages`. Para «Iniciar con Windows» no crea
ninguna entrada en el Registro. Activa una tarea de inicio, que Windows muestra entre sus
aplicaciones de inicio, en Configuración y en el Administrador de tareas, donde usted también puede
desactivarla.

Una copia de seguridad va solo al archivo que usted elige, y contiene sus imágenes. Guárdela con el
mismo cuidado que las propias imágenes.

Para quitarlo todo, desinstale Polar Pins y después elimine la carpeta de su perfil. En el caso de
la copia portátil, elimine la carpeta en la que la extrajo. Cuando usted desinstala la copia de
Microsoft Store, Windows elimina con ella su perfil y, por tanto, las fotos que contiene: haga
antes una copia de seguridad del perfil si quiere conservarlas.

## Microsoft Store

La copia de Microsoft Store es el mismo programa, y tampoco envía nada. Pero Microsoft la
distribuye, igual que sus actualizaciones, y Windows comunica a Microsoft cómo se usan las
aplicaciones de Microsoft Store y cuándo fallan, en la medida en que lo permite la configuración de
Windows: consulte allí «Diagnósticos y comentarios». La
[declaración de privacidad de Microsoft](https://www.microsoft.com/privacy/privacystatement) dice
qué recopila Microsoft y qué hace con ello.

Microsoft muestra al autor una parte de ello, como hace con todas las aplicaciones de Microsoft
Store:

- **Cifras**: cuántas personas obtuvieron Polar Pins, lo instalaron, lo usan y durante cuánto
  tiempo, y lo desinstalaron. Llegan por día, país, tipo de dispositivo y versión de Windows y de
  Polar Pins, y por el grupo de edad y el género que las personas han indicado a Microsoft. No las
  acompaña ningún nombre ni ninguna dirección.
- **Fallos**: en qué punto del programa se cerró de forma inesperada o dejó de responder, con el
  día, el país, la versión de Windows y el modelo del equipo. Durante 30 días, el autor también
  puede obtener el informe que Windows hizo del fallo. Windows envía un informe así solo si usted
  ha elegido enviar datos de diagnóstico opcionales. Puede contener algo de lo que el programa
  tenía en la memoria en ese momento, como el nombre de un archivo o una parte de una imagen. El
  autor elimina un informe en cuanto se entiende el fallo y, como muy tarde, a los 30 días.
- **Compras**: usted paga a Microsoft, y Microsoft no da al autor su nombre ni los datos de su
  tarjeta o de su cuenta. De cada compra y de cada reembolso, el autor ve un número, la fecha, el
  precio y el impuesto, si se pagó con tarjeta, con PayPal o de otra manera, y el país y, para el
  impuesto, el estado o la provincia, la ciudad y el código postal.
- **Reseñas**: lo que usted escribe sobre Polar Pins en Microsoft Store, que todo el mundo puede
  leer allí, con el nombre que Microsoft Store muestra de usted. El autor también ve su país, sus
  versiones de Windows y de Polar Pins, y en qué tipo de equipo lo escribió.

El autor usa esto para encontrar fallos y para ver dónde se usa Polar Pins, y no se lo da a nadie.

## La ventana de ayuda

Las páginas de la ayuda y sus imágenes están integradas en Polar Pins, y el propio programa las
dibuja. La ayuda no se conecta a nada. Los enlaces a otros sitios se abren en su navegador.

## Este sitio

Este sitio no utiliza cookies, no tiene analítica web y no carga nada de otros sitios. El único
script del sitio muestra la hora y la fecha de su equipo en la barra de tareas que dibujan dos de
las páginas, y no envía nada. El sitio está alojado en Amazon Web Services, que trata su dirección
IP para enviarle las páginas. Los registros de acceso del sitio están desactivados.

## Correo

El correo enviado a [support@polarpins.com](mailto:support@polarpins.com), y a
[conduct@polarpins.com](mailto:conduct@polarpins.com), donde se informa de problemas con la
conducta de otras personas, lo recibe Amazon Web Services, que lo reenvía al autor. Allí se guarda
una copia durante 30 días y después se elimina. El autor usa su mensaje para responderle y para
examinar lo que usted escribe, y para nada más.
