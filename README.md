## ANALIZADOR DE CIRCUITOS DE CORRIENTE CONTINUA

El presente proyecto tiene como objetivo obtener 
los voltajes, corrientes y potencias de los componentes de un circuito electrico,
para poder facilitar con los calculos a los estudiantes

---

## Compilacion 

### Windows (GCC)
```bash
gcc -std=c11 -Wall -Wextra "src/*.c" -o analizador.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lm
```

---

## Ejecución 
```
./analizador.exe 
```

una vez abierto, sale un menu en consola con estas opciones:
1. cargar circuito desde archivo (`.txt` / PSpice)
2. analizar circuito
3. ver resultados y esquema en consola
4. exportar resultados a archivos `.csv`
5. renderizar circuito en ventana grafica
6. salir

---

## Formato 
ejemplo `(samples/circuito_pspice.txt)`:
```spice
* Circuito de referencia del Entregable 1 (Sintaxis PSpice)
V1 IZQ 0 DC 5V
V2 DER 0 DC -3V
R1 IZQ CENTRO 2
R2 CENTRO DER 4
R3 CENTRO 0 8
.END
```

cada linea representa un componente, y sus datos van separados por espacios

hay dos tipos de componentes:
- fuentes de voltaje `V` (en voltios, formato: `V1 nodo_pos nodo_neg DC valor` o `V V1 nodo_pos nodo_neg valor`)
- resistores `R` (en ohmios, formato: `R1 nodo_a nodo_b valor` o `R R1 nodo_a nodo_b valor`)

algunos detalles extra del archivo:
- el nodo de tierra/referencia se pone como `0` o `GND`
- acepta sufijos comunes para los valores (`p`, `n`, `u`, `m`, `k`, `M`/`meg`, `G` y `V`)
- ignora comentarios que empiecen con `*`, `#` o `;`, y deja de leer al llegar a `.END`

como maximo se puede colocar:
- 24 nodos (incluyendo referencia)
- 48 componentes

--- 


### Calculo y análisis

para realizar los calculos se aplica la ley de Ohm y las leyes de Kirchhoff (analisis nodal modificado). con eso se arma un sistema de ecuaciones que se resuelve por eliminacion gaussiana con pivoteo parcial

antes de calcular, el programa revisa que el circuito este conectado a `GND`, que no queden nodos sueltos y que no haya lazos invalidos o fuentes en paralelo. despues verifica que se cumplan LCK, LVK y el balance de potencia

---

### Output

en la consola se muestra un esquema simple en texto, los voltajes por nodo, las corrientes y potencias por componente, y si cumple con Kirchhoff

se generan archivos `.csv` al exportar con un prefijo; genera `{prefijo}_nodos.csv`, `{prefijo}_componentes.csv` y `{prefijo}_verificacion.csv`

abre una ventana 2D con raylib dibujando los nodos, resistencias y fuentes con sus valores, junto con un panel lateral con los resultados y la verificacion (presionar `ESC` para volver al menu)

---