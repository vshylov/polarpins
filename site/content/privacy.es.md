+++
title = "Privacidad"
description = "Qué datos conserva Polar Pins en su equipo y política de privacidad."
+++

Esta página es una traducción. En caso de discrepancia con la [versión en inglés](@/privacy.md),
prevalece el texto en inglés.

Polar Pins y este sitio web son obra de Vladimir Shylov (en adelante, «el autor»). Si tiene alguna
consulta sobre sus datos o desea solicitar la eliminación de cualquier información suya que obre en
poder del autor, escriba a [support@polarpins.com](mailto:support@polarpins.com).

## El programa

Polar Pins no envía ningún dato ni al autor ni a terceros. Funciona sin cuentas de usuario, sin
telemetría y sin publicidad, no comprueba actualizaciones en línea y carece por completo de código
de red.

La versión instalada almacena en su equipo, dentro de su cuenta de usuario de Windows, únicamente
lo siguiente:

- **Su perfil**, en `%APPDATA%\PolarPins`: copias de las imágenes añadidas, la ubicación y el
  estilo de las fotos en el escritorio, así como su configuración. Sus archivos originales no se
  modifican nunca.
- **Un archivo de registro**, `PolarPins.log`, dentro de la carpeta del perfil (y en la carpeta del
  programa hasta la versión 0.6.0). Se reinicia cada vez que arranca Polar Pins y anota las
  acciones del programa y posibles errores mediante códigos numéricos, sin guardar imágenes,
  leyendas ni nombres de archivo.
- **Una entrada de inicio automático** en la rama de su usuario del Registro de Windows, solo si
  activa la opción «Iniciar con Windows».

Por su parte, la versión portátil guarda el perfil en la carpeta `Data`, junto al ejecutable, y no
escribe nada en el Registro. Tenga presente que cualquiera que tenga acceso a esa carpeta tendrá
también acceso a sus imágenes.

La edición de Microsoft Store conserva el perfil y el registro en la carpeta aislada de datos que
Windows le asigna bajo `%LOCALAPPDATA%\Packages`. Al activar «Iniciar con Windows» no modifica el
Registro, sino que habilita una tarea de inicio que aparece en la lista de aplicaciones de inicio
de Configuración y del Administrador de tareas, desde donde puede desactivarse en cualquier
momento.

Las copias de seguridad se guardan exclusivamente en el archivo que usted elija e incluyen copias
de sus imágenes: protéjalas con el mismo cuidado que sus fotografías originales.

Para eliminar todo rastro de la versión instalada, desinstale Polar Pins y borre a continuación la
carpeta de su perfil. En la versión portátil basta con borrar la carpeta donde extrajo el archivo.
Al desinstalar la edición de Microsoft Store, Windows elimina automáticamente su perfil junto con
las fotos que contiene: exporte antes una copia de seguridad si desea conservarlas.

## Microsoft Store

La edición distribuida en Microsoft Store es exactamente el mismo programa y tampoco envía datos
por su cuenta. No obstante, Microsoft gestiona su entrega y sus actualizaciones, y Windows remite a
Microsoft diagnósticos de uso y fallos de las aplicaciones de la tienda en función de los ajustes
de su sistema (apartado «Diagnósticos y comentarios»). En la
[declaración de privacidad de Microsoft](https://www.microsoft.com/privacy/privacystatement) se
detalla qué información recopila Microsoft y cómo la trata.

Al igual que con cualquier aplicación de la tienda, Microsoft facilita al autor estadísticas
agregadas:

- **Estadísticas**: cuántas personas han adquirido, instalado o desinstalado Polar Pins, y con qué
  frecuencia y durante cuánto tiempo se utiliza, desglosado por día, país, tipo de dispositivo,
  versiones de Windows y de Polar Pins, así como por franja de edad y género declarados ante
  Microsoft. Estos datos no incluyen nombres ni direcciones.
- **Informes de fallos**: en qué punto del programa se produjo un cierre inesperado o un bloqueo,
  junto con la fecha, el país, la versión de Windows y el modelo del equipo. Durante 30 días el
  autor puede acceder además al informe técnico generado por Windows, que solo se envía si usted
  autorizó el envío de datos de diagnóstico opcionales. Dicho volcado puede contener fragmentos que
  residían en la memoria en ese instante, como un nombre de archivo o parte de una imagen. El autor
  elimina el informe en cuanto se aclara la causa del fallo y, a más tardar, en un plazo de 30
  días.
- **Compras**: el pago se tramita con Microsoft, que no revela al autor ni su nombre ni los datos
  de su tarjeta o cuenta. Por cada compra o reembolso, el autor solo ve un identificador, la fecha,
  el importe y los impuestos, el medio de pago empleado (tarjeta, PayPal u otro), el país y, a
  efectos fiscales, la región o provincia, la localidad y el código postal.
- **Reseñas**: el comentario público que deje sobre Polar Pins en la tienda bajo su nombre visible,
  junto con el país, las versiones de Windows y de Polar Pins y el tipo de equipo desde el que se
  escribió.

El autor emplea esta información únicamente para corregir errores y conocer dónde se utiliza Polar
Pins, sin cederla a nadie.

## La ventana de ayuda

Las páginas e ilustraciones de la ayuda están integradas en Polar Pins y las dibuja el propio
programa. La ayuda no establece ninguna conexión de red; los enlaces externos se abren en su
navegador.

## Este sitio

Este sitio web no instala cookies, no utiliza herramientas de analítica y no carga recursos de
terceros. Su único script muestra la hora y la fecha locales de su equipo en la barra de tareas
dibujada en dos de sus páginas, sin enviar dato alguno. El sitio está alojado en Amazon Web
Services, que procesa su dirección IP únicamente para servirle las páginas. Los registros de acceso
del servidor están desactivados.

## Correo electrónico

Los mensajes enviados a [support@polarpins.com](mailto:support@polarpins.com) y los avisos sobre
conducta remitidos a [conduct@polarpins.com](mailto:conduct@polarpins.com) se reciben a través de
Amazon Web Services y se reenvían al autor. En el servidor se conserva una copia durante 30 días
antes de borrarse automáticamente. El autor utiliza sus correos exclusivamente para estudiar su
consulta y responderle.
