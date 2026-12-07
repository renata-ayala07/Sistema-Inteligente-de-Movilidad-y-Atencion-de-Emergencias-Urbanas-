# Sistema-Inteligente-de-Movilidad-y-Atención-de-Emergencias-Urbanas-
Proyecto integrador de la materia de Estructuras de Datos Avanzadas. Universidad Autónoma de Aguascalientes.

## Descripción del proyecto
Este proyecto es un programa de consola, escrito en C++, que representa una ciudad ficticia como un grafo (18 ubicaciones unidas por 32 calles) y ayuda a decidir cómo responder a las emergencias que ocurren en ella. A partir de los datos de la ciudad, el programa puede decir qué lugares se alcanzan desde cada estación de emergencia, calcular la ruta más rápida o más corta hacia un incidente, detectar qué sectores quedan incomunicados por las calles de un solo sentido, proponer la red de conexiones de menor costo y repartir las brigadas y ambulancias disponibles entre los incidentes.
Para eso se implementaron diez algoritmos de grafos: BFS y DFS para los recorridos, Dijkstra y Floyd-Warshall para las rutas, Kosaraju para las calles de un solo sentido, Kruskal y Prim para la red de menor costo, la verificación de grafos bipartitos y el pareo máximo de Kuhn para asignar brigadas, y el algoritmo húngaro para asignar ambulancias. La opción de atención integral del menú los encadena para resolver una emergencia completa, desde revisar la conectividad hasta elegir ambulancia y hospital.
La ciudad es simulada. Sus datos (ubicaciones, calles con distancia, tiempo y costo, ambulancias, brigadas e incidentes) están en el archivo data/ciudad.txt, y se pueden cambiar editando ese archivo o desde la opción "Modificar datos" del propio programa.

El repositorio está organizado así:
src/main.cpp        Código fuente del programa (todos los algoritmos)
tests/pruebas.cpp   Pruebas automáticas de los algoritmos
data/ciudad.txt     Datos de la ciudad
docs/               Documentación del proyecto
README.md           Este archivo

## Requisitos de instalación
Solo se necesita un compilador de C++ que soporte el estándar C++17. El proyecto se probó con g++ (GCC 13) y no usa librerías externas, únicamente la biblioteca estándar.

**Windows.** Se puede instalar g++ con MSYS2. Se descarga el instalador de https://www.msys2.org, se abre la terminal "MSYS2 UCRT64" y se ejecuta: pacman -S mingw-w64-ucrt-x86_64-gcc
Después hay que agregar la carpeta C:\msys64\ucrt64\bin al PATH de Windows. Si solo se quiere probar en una ventana de PowerShell, basta con ejecutar en ella $env:Path += ";C:\msys64\ucrt64\bin". Para comprobar que quedó bien: g++ --version

**Linux.** En Debian o Ubuntu: sudo apt install g++.

**macOS.** Se instalan las herramientas de línea de comandos con xcode-select --install.

## Instrucciones de ejecución
Todos los comandos se ejecutan desde la carpeta raíz del proyecto, la que contiene las carpetas src, tests y data. El programa busca los datos en data/ciudad.txt a partir de esa carpeta; si no los encuentra, lo avisa y se cierra.

Para compilar y ejecutar el programa: g++ -std=c++17 -o emergencias src/main.cpp

En Windows se ejecuta con .\emergencias.exe y en Linux o macOS con ./emergencias . También se puede indicar otro archivo de datos, por ejemplo ./emergencias otra_ciudad.txt, siempre que tenga el mismo formato.

Para compilar y correr las pruebas automáticas: g++ -std=c++17 -o pruebas tests/pruebas.cpp

Se ejecutan con .\pruebas.exe en Windows o ./pruebas en Linux y macOS. Si todo está bien, la última línea que imprimen es Pruebas: 49 | Correctas: 49 | Fallidas: 0.

## Ejemplos de uso
Al iniciar, el programa carga los datos y muestra el menú principal. Las ubicaciones se eligen por su número (de 0 a 17), y la opción 1 las muestra todas junto con las calles, ambulancias, brigadas e incidentes.

Datos cargados desde data/ciudad.txt.
```
===============================================
 SISTEMA INTELIGENTE DE ATENCION DE EMERGENCIAS
===============================================
1. Consultar datos de la ciudad
2. Recorridos (BFS / DFS)
3. Calles de un solo sentido (Kosaraju)
4. Rutas de emergencia (Dijkstra / Floyd-Warshall)
5. Infraestructura (Kruskal / Prim)
6. Asignacion de recursos (Bipartito / Kuhn / Hungaro)
7. ATENCION INTEGRAL DE EMERGENCIAS
8. Modificar datos
0. Salir
Seleccione una opcion:
```

**Ruta más rápida entre dos lugares.** Se elige la opción 4 y luego la 1 (Dijkstra). Con origen 3 (Estación Norte), destino 6 (Zona Centro) y el criterio de menor tiempo, el resultado es:

DIJKSTRA: Estacion Norte -> Zona Centro
Ruta: Estacion Norte -> Cruce Alameda -> Zona Centro
Distancia total: 6 km
Tiempo estimado: 12 minutos
Criterio utilizado: menor tiempo.

**Calles de un solo sentido.** La opción 3 ejecuta Kosaraju. Con los datos originales la Clínica Oriente queda separada del resto, porque su única calle es de un solo sentido:

KOSARAJU: componentes fuertemente conexas (2)
Componente 1 (17): Hospital Central | Cruce Alameda | Estacion Norte | ...
Componente 2 (1): Clinica Oriente
Calles de un solo sentido consideradas: 3->15, 5->16, 9->17, 10->15


**Asignación de ambulancias.** La opción 6 y luego la 3 ejecutan el algoritmo húngaro, que reparte las ambulancias entre los incidentes médicos minimizando el tiempo total de traslado:

A4 (Avanzada) desde Estacion Centro -> E1 en Zona Centro | 4 minutos
A5 (Basica) desde Estacion Sur -> E3 en Zona Sur | 6 minutos
A3 (Basica) desde Estacion Centro -> E4 en Zona Oriente | 11 minutos
Incidentes con ambulancia: 3 de 3
Suma de tiempos de traslado: 21 minutos

**Modificar los datos y ver cómo cambia la solución.** En la opción 8 se puede bloquear una calle, cambiar sus pesos o mover un incidente. Por ejemplo, al bloquear la conexión 26 (Zona Oriente – Clínica Oriente) y correr de nuevo un recorrido BFS desde la Estación Norte (opción 2, luego 1, ubicación 3), la clínica deja de ser alcanzable:

Ubicaciones alcanzadas: 17 de 18
NO alcanzables (sectores desconectados):
  - Clinica Oriente

Para volver a los datos originales se usa la opción 8 y luego la 4, que recarga el archivo data/ciudad.txt.

**Atención integral.** La opción 7 ejecuta en un solo paso todo el flujo: revisa la conectividad, detecta los sectores con acceso restringido, busca la estación más cercana a cada incidente, asigna brigadas con Kuhn, asigna ambulancias con el algoritmo húngaro, elige el hospital destino de cada traslado con Floyd-Warshall, calcula la red de menor costo con Kruskal y Prim, y termina con un resumen y recomendaciones.

## Integrantes y tecnologías utilizadas

**Integrantes**

- Valentina Bañuelos Oropeza: BFS y DFS, representación del grafo y carga de datos.
- Alexa Ximena Rodríguez Solis: Dijkstra y Floyd-Warshall, módulo de rutas.
- Renata Duran Loera: Kosaraju y verificación de grafos bipartitos, análisis de conectividad.
- Camila Elizabeth Peñaranda Martínez: Kruskal y Prim, módulo de infraestructura.
- Renata Ayala Jiménez: Pareo máximo de Kuhn y algoritmo húngaro, módulo de asignación.

**Tecnologías**

El programa está escrito en C++ (estándar C++17) y se compila con g++. Se usó Git y GitHub para el control de versiones y el trabajo en equipo, y Visual Studio Code para escribir el código.

