/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda del NAVEGADOR. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Hace falta un ESP32 con LINCE Web y con Internet.\nToca un favorito, o escribe arriba una dirección. Si escribes palabras, las busca en FrogFind.\n`EXIT` vuelve a la página anterior. En la portada, cierra la app.\nLa radio sigue funcionando. La app no transmite.",
    "You need an ESP32 with LINCE Web and Internet.\nTouch a favorite, or type an address at the top. If you type words, it searches them in FrogFind.\n`EXIT` goes back to the previous page. On the home screen, it closes the app.\nThe radio keeps working. The app does not transmit." } },
{ { "MOVERSE", "MOVING AROUND" }, {
    "Arrastra el dedo: la página sigue sola y se va parando. `MULTI` también sube y baja.\nAl bajar, la barra se esconde. Sube un poco, o toca, y vuelve.\n#EL TAMAÑO\n`A-` y `A+`: siete tamaños. El texto se reparte siempre a lo ancho.\nToca dos veces: letra grande, y otra vez, normal.\nToca dos veces sin soltar la segunda y mueve el dedo arriba o abajo: el tamaño cambia poco a poco.",
    "Drag your finger: the page keeps going and slows down. `MULTI` also scrolls.\nWhen you go down, the bar hides. Go up a little, or touch, and it returns.\n#THE SIZE\n`A-` and `A+`: seven sizes. The text always fits the width.\nTouch twice: big text, and again, normal.\nTouch twice, keep the second one and move up or down: the size changes little by little." } },
{ { "ENLACES Y FOTOS", "LINKS AND PICTURES" }, {
    "En azul, los enlaces. Mantén el dedo en uno para ver su dirección o guardarlo.\nEl cuadrito es una foto. Tócalo y se baja. Valen JPEG, PNG y BMP de hasta 64 KB.\nLos formularios sencillos funcionan: cuadros, listas y casillas. Los que mandan datos por `POST`, no.",
    "Links are blue. Hold one to see its address or save it.\nThe small frame is a picture. Touch it to load it. JPEG, PNG and BMP up to 64 KB.\nSimple forms work: boxes, lists and check marks. The ones that send data with `POST` do not." } },
{ { "LO QUE NO HACE", "WHAT IT CANNOT DO" }, {
    "Entiende HTML5: títulos, listas, tablas, enlaces y formularios. No tiene JavaScript, ni vídeo, ni sesiones con clave.\nEl ESP32 da 64 KB de cada página. Si se corta, toca `VERLA SIMPLIFICADA`. Entonces pasa por FrogFind, que ve la dirección que pides. Allí toca `Continue`.\nCon `Ir directo al contenido` se salta el menú de la página. Sube y lo verás.",
    "It understands HTML5: headings, lists, tables, links and forms. No JavaScript, no video, no sessions with a password.\nThe ESP32 gives 64 KB of each page. If it is cut, touch `SHOW IT SIMPLIFIED`. It then goes through FrogFind, which sees the address you ask for. Touch `Continue` there.\n`Go straight to the content` skips the page menu. Go up to see it." } },
{ { 0 }, { 0 } } };
