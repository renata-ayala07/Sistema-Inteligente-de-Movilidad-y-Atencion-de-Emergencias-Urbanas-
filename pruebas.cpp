// ============================================================
// PRUEBAS AUTOMATICAS
// Por algoritmo: caso sencillo (verificable a mano), caso del proyecto,
// caso limite y caso sin solucion.
// Compilar:  g++ -std=c++17 -o pruebas tests/pruebas.cpp
// Ejecutar:  ./pruebas      (desde la carpeta del proyecto, para leer data/ciudad.txt)
// ============================================================
#define SIN_MAIN
#include "../src/main.cpp"

static int total = 0, fallos = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            cout << "  [FALLO] " << msg << "  (linea " << __LINE__ << ")\n";   \
        }                                                                      \
    } while (0)

static void seccion(const string& s) { cout << "\n== " << s << " ==\n"; }

// Grafo de prueba: n vertices sin conexiones
static void grafoNuevo(int n) {
    limpiarDatos();
    for (int i = 0; i < n; ++i) agregarUbicacion(i, "V" + to_string(i), "Interseccion");
    reconstruirGrafo();
}
// Conexion con tiempo = distancia = costo = w
static void ar(int o, int d, int w, bool uni = false) { agregarConexion(o, d, w, w, w, uni); }

// Carga los datos reales del proyecto desde data/ciudad.txt
static void cargarProyecto() {
    string error;
    if (!cargarDatos("data/ciudad.txt", error) && !cargarDatos("../data/ciudad.txt", error)) {
        cout << "No se pudieron cargar los datos del proyecto: " << error << "\n"
             << "Ejecute las pruebas desde la carpeta del proyecto.\n";
        exit(2);
    }
}

static void pruebasBFS_DFS() {
    seccion("BFS y DFS");
    grafoNuevo(4); ar(0, 1, 1); ar(1, 2, 1); ar(2, 3, 1);
    vector<int> niv;
    CHECK((BFS(0, &niv) == vector<int>{0, 1, 2, 3}), "BFS en un camino visita 0,1,2,3");
    CHECK(niv[3] == 3, "BFS: el vertice 3 esta a 3 conexiones");
    CHECK((DFS(0) == vector<int>{0, 1, 2, 3}), "DFS en un camino visita 0,1,2,3");

    grafoNuevo(1);
    CHECK(BFS(0).size() == 1 && DFS(0).size() == 1, "limite: un solo vertice");

    grafoNuevo(4); ar(0, 1, 1); ar(2, 3, 1);
    CHECK(BFS(0, &niv).size() == 2 && niv[2] == -1, "sin solucion: BFS no alcanza el otro sector");
    CHECK(DFS(0).size() == 2, "sin solucion: DFS no alcanza el otro sector");

    cargarProyecto();
    CHECK((int)BFS(3).size() == 18, "proyecto: BFS desde Estacion Norte alcanza las 18 ubicaciones");
    CHECK((int)DFS(3).size() == 18, "proyecto: DFS desde Estacion Norte alcanza las 18 ubicaciones");
    // Se bloquea la unica calle de la Clinica Oriente (9-17): queda desconectada
    for (size_t i = 0; i < aristas.size(); ++i)
        if (aristas[i].origen == 9 && aristas[i].destino == 17) {
            aristas.erase(aristas.begin() + i);
            break;
        }
    reconstruirGrafo();
    CHECK((int)BFS(3).size() == 17, "proyecto: sin la calle 9-17, BFS alcanza solo 17 ubicaciones");
}

static void pruebasKosaraju() {
    seccion("Kosaraju (componentes fuertemente conexas)");
    grafoNuevo(4); ar(0, 1, 1, true); ar(1, 2, 1, true); ar(2, 0, 1, true); ar(2, 3, 1, true);
    CHECK(Kosaraju().size() == 2, "ciclo 0,1,2 mas vertice 3: 2 componentes");

    grafoNuevo(3); ar(0, 1, 1); ar(1, 2, 1);
    CHECK(Kosaraju().size() == 1, "limite: red bidireccional, 1 componente");

    grafoNuevo(3); ar(0, 1, 1, true); ar(1, 2, 1, true);
    CHECK(Kosaraju().size() == 3, "camino dirigido: cada vertice es una componente (3)");

    cargarProyecto();
    auto c = Kosaraju();
    bool aislada = false;
    for (auto& comp : c) if (comp.size() == 1 && comp[0] == 17) aislada = true;
    CHECK(c.size() == 2, "proyecto: 2 componentes");
    CHECK(aislada, "proyecto: la Clinica Oriente (17) es una componente aparte");
}

static void pruebasDijkstra() {
    seccion("Dijkstra");
    grafoNuevo(3); ar(0, 1, 5); ar(1, 2, 5); ar(0, 2, 20);
    Ruta r = Dijkstra(0, 2, TIEMPO);
    CHECK(r.existe && r.total == 10 && (r.camino == vector<int>{0, 1, 2}), "triangulo: 0->1->2 cuesta 10, no 20");

    r = Dijkstra(1, 1, TIEMPO);
    CHECK(r.existe && r.total == 0 && r.camino.size() == 1, "limite: origen = destino");

    grafoNuevo(3); ar(0, 1, 1);
    CHECK(!Dijkstra(0, 2, TIEMPO).existe, "sin solucion: vertice aislado");

    cargarProyecto();
    r = Dijkstra(3, 6, TIEMPO);   // Estacion Norte -> Zona Centro
    CHECK(r.existe && r.total == 12 && (r.camino == vector<int>{3, 11, 6}),
          "proyecto: Estacion Norte -> Zona Centro = 12 min por Cruce Alameda");
    CHECK(Dijkstra(3, 6, DISTANCIA).total == 6, "proyecto: por distancia, 6 km");
}

static void pruebasFloyd() {
    seccion("Floyd-Warshall");
    grafoNuevo(3); ar(0, 1, 5); ar(1, 2, 5); ar(0, 2, 20);
    ResultadoFloyd f = FloydWarshall(DISTANCIA);
    CHECK(f.dist[0][2] == 10 && (rutaFloyd(f, 0, 2) == vector<int>{0, 1, 2}), "triangulo: distancia 0->2 = 10 por 1");
    CHECK(f.dist[0][0] == 0, "limite: distancia a si mismo = 0");

    grafoNuevo(3); ar(0, 1, 1);
    f = FloydWarshall(DISTANCIA);
    CHECK(f.dist[0][2] >= INF && rutaFloyd(f, 0, 2).empty(), "sin solucion: no hay ruta a vertice aislado");

    cargarProyecto();
    f = FloydWarshall(TIEMPO);
    bool igual = true;
    for (int i = 0; i < numNodos() && igual; ++i)
        for (int j = 0; j < numNodos(); ++j) {
            Ruta r = Dijkstra(i, j, TIEMPO);
            if (!r.existe || r.total != f.dist[i][j]) { igual = false; break; }
        }
    CHECK(igual, "proyecto: Floyd-Warshall coincide con Dijkstra en todos los pares");
}

static void pruebasKruskalPrim() {
    seccion("Kruskal y Prim");
    // Cuadrado con diagonal; costos 1,2,3,10,4 => arbol minimo = 1+2+3 = 6
    grafoNuevo(4); ar(0, 1, 1); ar(1, 2, 2); ar(2, 3, 3); ar(3, 0, 10); ar(0, 2, 4);
    ResultadoMST k = Kruskal(), p = Prim();
    CHECK(k.conectado && k.total == 6 && k.aristas.size() == 3, "Kruskal: costo 6 con 3 aristas");
    CHECK(p.conectado && p.total == 6 && p.aristas.size() == 3, "Prim: costo 6 con 3 aristas");

    grafoNuevo(1);
    CHECK(Kruskal().conectado && Kruskal().total == 0, "limite: un vertice, costo 0");

    grafoNuevo(4); ar(0, 1, 1); ar(2, 3, 1);
    CHECK(!Kruskal().conectado && !Prim().conectado, "sin solucion: red desconectada, no hay arbol de expansion");

    cargarProyecto();
    k = Kruskal(); p = Prim();
    CHECK(k.conectado && p.conectado, "proyecto: la red es conexa");
    CHECK(k.total == p.total, "proyecto: Kruskal y Prim dan el mismo costo total");
    CHECK(k.aristas.size() == 17, "proyecto: el arbol tiene 17 aristas (18 vertices)");
}

static void pruebasBipartito() {
    seccion("Grafo bipartito");
    vector<int> color;
    CHECK(esBipartito(vector<vector<int>>{{1, 3}, {0, 2}, {1, 3}, {2, 0}}, color), "ciclo de 4 vertices es bipartito");
    CHECK(!esBipartito(vector<vector<int>>{{1, 2}, {0, 2}, {0, 1}}, color), "sin solucion: un triangulo NO es bipartito");
    CHECK(esBipartito(vector<vector<int>>{{}}, color), "limite: un vertice aislado es bipartito");
    cargarProyecto();
    CHECK(esBipartito(grafoBrigadasIncidentes(), color), "proyecto: brigadas-incidentes es bipartito");
}

static void pruebasPareo() {
    seccion("Pareo maximo (Kuhn)");
    limpiarDatos();
    brigadas = {{"B1", 0, "Bomberos", 3}, {"B2", 0, "Bomberos", 3}};
    incidentes = {{"E1", 0, "Incendio", "Alta", 0}, {"E2", 0, "Incendio", "Alta", 0}};
    CHECK(MatchingMaximo().tamano == 2, "2 bomberos, 2 incendios: pareo de tamano 2");

    brigadas = {{"B1", 0, "Bomberos", 3}};
    CHECK(MatchingMaximo().tamano == 1, "limite: 1 brigada, 2 incendios: pareo de tamano 1");

    incidentes = {{"E1", 0, "Emergencia medica", "Alta", 1}};
    ResultadoPareo r = MatchingMaximo();
    CHECK(r.tamano == 0 && r.matchIncidente[0] == -1, "sin solucion: no hay brigada de atencion medica");

    cargarProyecto();
    r = MatchingMaximo();
    CHECK(r.tamano == 5, "proyecto: los 5 incidentes quedan cubiertos");
    bool compat = true;
    for (size_t j = 0; j < incidentes.size(); ++j)
        if (r.matchIncidente[j] == -1 || !compatibleBrigada(brigadas[r.matchIncidente[j]], incidentes[j]))
            compat = false;
    CHECK(compat, "proyecto: cada brigada asignada es compatible");
    int libres = 0;
    for (int m : r.matchBrigada) if (m == -1) libres++;
    CHECK(libres == 1, "proyecto: sobra 1 brigada (6 brigadas, 5 incidentes)");
}

static void pruebasHungaro() {
    seccion("Algoritmo hungaro");
    vector<vector<long long>> m = {{4, 1, 3}, {2, 0, 5}, {3, 2, 2}};   // minimo = 5
    vector<int> a = hungaro(m);
    CHECK(m[0][a[0]] + m[1][a[1]] + m[2][a[2]] == 5, "matriz 3x3: costo minimo 5");
    CHECK((a == vector<int>{1, 0, 2}), "asignacion esperada 1,0,2");

    vector<vector<long long>> r = {{9, 2, 7, 8}, {6, 4, 3, 7}};         // rectangular
    a = hungaro(r);
    CHECK(r[0][a[0]] + r[1][a[1]] == 5, "matriz 2x4: costo minimo 2+3 = 5");
    CHECK(hungaro(vector<vector<long long>>{{7}}) == vector<int>{0}, "limite: matriz 1x1");

    cargarProyecto();
    AsignacionAmbulancias x = AsignarAmbulancias();
    CHECK(x.incidentes.size() == 3 && x.asignados == 3, "proyecto: 3 incidentes medicos, 3 ambulancias asignadas");
    bool distintas = true, e1Avanzada = true;
    for (size_t i = 0; i < x.incidentes.size(); ++i) {
        for (size_t j = i + 1; j < x.incidentes.size(); ++j)
            if (x.ambulancia[i] == x.ambulancia[j]) distintas = false;
        if (incidentes[x.incidentes[i]].id == "E1" && ambulancias[x.ambulancia[i]].tipo != "Avanzada")
            e1Avanzada = false;
    }
    CHECK(distintas, "proyecto: no se repite ninguna ambulancia");
    CHECK(e1Avanzada, "proyecto: E1 (2 pacientes) recibe ambulancia avanzada");

    ambulancias.resize(1);   // solo A1 (basica): no puede atender E1
    CHECK(AsignarAmbulancias().asignados == 1, "sin solucion parcial: con una ambulancia basica solo se atiende 1");
    ambulancias.clear();
    CHECK(AsignarAmbulancias().asignados == 0, "sin solucion: sin ambulancias no se asigna ninguna");
}

int main() {
    pruebasBFS_DFS();
    pruebasKosaraju();
    pruebasDijkstra();
    pruebasFloyd();
    pruebasKruskalPrim();
    pruebasBipartito();
    pruebasPareo();
    pruebasHungaro();

    cout << "\n=========================================\n";
    cout << "Pruebas: " << total << " | Correctas: " << total - fallos
         << " | Fallidas: " << fallos << "\n";
    return fallos == 0 ? 0 : 1;
}
