# Hoja Brava

Intento de port a PC (Linux) de la versión europea de *Super Mario Bros. 3* de NES, hecho con [NESRecomp](https://github.com/mstan/nesrecomp).

> **En pruebas.** Arranca y se ha jugado la primera pantalla, nada más. Falta probar el juego entero, de principio a fin. Lo iré haciendo cuando tenga tiempo, apuntando los errores y corrigiéndolos.

**Este repositorio no incluye el juego.** Cada persona tiene que poner su propia copia. Tampoco se reparten ejecutables, porque el programa compilado lleva el juego dentro.

## Qué se ha hecho

- El juego funciona a su velocidad original PAL, 50 FPS.
- Proporción de la imagen a elegir: píxel exacto, 8:7, 4:3 o 16:9 estirada.
- Contador de FPS arriba a la derecha.
- Pantalla completa que llena el alto sin deformar los píxeles en vertical.
- Escala de ventana hasta 8x, para monitores 4K.
- Ventana de inicio sin logos de consolas.

## Qué falta y qué falla

- [ ] Probar el juego completo.
- [ ] Solo cerca del 2 % del código corre recompilado. El resto va interpretado, como en un emulador. Es lo principal por mejorar.
- [ ] Salen cuadrados negros al cambiar de zona. Falta saber si ya los tenía el juego original.
- [ ] En una partida a 60 Hz, la concha no sacó la hoja del primer bloque. Falta comprobarlo a 50 Hz.
- [ ] El personaje saltaba de sitio. Parece que era el avance rápido, que viene puesto en el gatillo derecho del mando. Se quita en `config.ini`, en `[Gamepad.Shortcuts]`, con `fast_forward = none`. Falta confirmarlo.
- [ ] A 60 Hz la música y el juego van un 20 % más rápidos, porque esta versión está hecha para 50.
- [ ] Panorámico de verdad, que enseñe más nivel en vez de estirar la imagen.

## Compilar

Hace falta git, CMake, Ninja, un compilador de C y C++, SDL2 y OpenGL. Solo se ha probado en Gentoo.

```sh
bash preparar.sh
cp /ruta/a/tu/juego.nes mario3.nes
cmake -S . -B build/menu -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/menu
./build/menu/hojabrava
```

Las opciones propias están dentro del juego, en **Esc > Hoja Brava**.

## Créditos y licencias

- **NESRecomp**, de mstan: [PolyForm Noncommercial 1.0.0](licencias/NESRecomp-LICENSE.md). No permite uso comercial.
- **recomp-ui**, de mstan (Matthew Stanley): [MIT](licencias/recomp-ui-LICENSE.txt).

Los parches de `patches/` modifican esos proyectos y siguen la licencia de cada uno.

Proyecto de fans sin ánimo de lucro, sin relación con Nintendo ni con mstan. Las marcas son de sus dueños. Hecho con ayuda de IA (Claude).
