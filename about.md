# L9 Trigger Finder

Para saber qué mueve un objeto, selecciónalo en el editor y pulsa **Ctrl+Shift+F**. El panel busca los triggers que apuntan a sus grupos. También puedes abrirlo con la lupa junto a deshacer y rehacer.

## Buscar por ID

- Elige el tipo de ID con las flechas. Prueba con un grupo, un color o un contador.
- Escribe un ID (`5`), un rango (`1-20`) o una lista (`3,7`).
- Pulsa **Filtro** para acotar los resultados por categoría.
- **Ir** selecciona el resultado y centra la vista en él.
- **Quien?** busca los triggers que activan los grupos del resultado. Usa **Atras** para volver a la búsqueda anterior.
- **Seleccionar todo** selecciona los resultados en el editor.

## Revisar las conexiones

Abre **IDs** y pulsa **Mostrar** para cambiar de filtro. **Sin triggers** muestra los ID que ningún trigger utiliza. **Sin objetos** ayuda a detectar referencias sin destino en los tipos de ID compatibles.

Pulsa **Ver** para consultar los triggers que usan un ID o **Ir** para seleccionar los objetos que lo tienen.

El buscador cambia la selección, la vista y, si hace falta, la capa visible. Los objetos del nivel quedan intactos.

## Límites

El buscador registra las referencias de las listas de remapeo, Random y Sequence. No sigue las cadenas de remapeo de Spawn. Tampoco incluye el canal de Rotate Gameplay ni los campos Extra ID de Event.
