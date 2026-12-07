// ============================================================
// SISTEMA INTELIGENTE DE MOVILIDAD Y ATENCION DE EMERGENCIAS URBANAS
// Programa completo en un solo archivo.
//
// Algoritmos (10): BFS, DFS, Dijkstra, Floyd-Warshall, Kosaraju,
//   grafo bipartito, Kruskal, Prim, pareo maximo (Kuhn) y hungaro.
//
// Compilar:  g++ -std=c++17 -o emergencias src/main.cpp
// Ejecutar:  ./emergencias   (en Windows: .\emergencias.exe)
// Los datos se leen de data/ciudad.txt (ejecutar desde la carpeta del proyecto).
// ============================================================
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <queue>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

const int INF = 1000000000;

// ============================================================
// 1. ESTRUCTURAS DE DATOS
// Grafo: vertices = ubicaciones, aristas = calles.
// Representacion: LISTA DE ADYACENCIA (grafo[u] = conexiones de u).
// ============================================================

enum Criterio { TIEMPO, DISTANCIA };

struct Conexion {          // elemento de la lista de adyacencia
    int destino;
    int distancia;         // kilometros
    int tiempo;            // minutos
    int costo;             // miles de pesos
};

struct Arista {            // calle completa (fuente de la lista de adyacencia)
    int origen, destino;
    int distancia, tiempo, costo;
    bool unidireccional;   // true: un solo sentido origen -> destino
};

struct Ubicacion { int id; string nombre; string tipo; };
struct Ambulancia { string id; int estacion; string tipo; int capacidad; string especialidad; };
struct Brigada { string id; int estacion; string especialidad; int personal; };
struct Incidente { string id; int ubicacion; string tipo; string prioridad; int pacientes; };

vector<Ubicacion> ubicaciones;
vector<vector<Conexion>> grafo;
vector<Arista> aristas;
vector<Ambulancia> ambulancias;
vector<Brigada> brigadas;
vector<Incidente> incidentes;

int numNodos() { return (int)ubicaciones.size(); }

bool idValido(int id) { return id >= 0 && id < numNodos(); }

string nombreUbicacion(int id) {
    return idValido(id) ? ubicaciones[id].nombre : "Ubicacion desconocida";
}

int pesoDe(const Conexion& c, Criterio k) {
    return k == TIEMPO ? c.tiempo : c.distancia;
}

vector<int> idsPorTipo(const string& tipo) {
    vector<int> r;
    for (const auto& u : ubicaciones)
        if (u.tipo == tipo) r.push_back(u.id);
    return r;
}

vector<int> estaciones() { return idsPorTipo("Emergencias"); }

vector<int> centrosMedicos() {
    vector<int> r = idsPorTipo("Hospital");
    vector<int> c = idsPorTipo("Centro medico");
    r.insert(r.end(), c.begin(), c.end());
    return r;
}

// ============================================================
// 2. CARGA DE DATOS (archivo data/ciudad.txt)
// Formato, un registro por linea, campos separados por '|':
//   U|id|nombre|tipo
//   C|origen|destino|km|minutos|costo|D   (D = doble sentido, U = un sentido)
//   A|id|estacion|tipo|capacidad|especialidad
//   B|id|estacion|especialidad|personal
//   I|id|ubicacion|tipo|prioridad|pacientes
// Las lineas que empiezan con '#' son comentarios.
// ============================================================

void limpiarDatos() {
    ubicaciones.clear();
    grafo.clear();
    aristas.clear();
    ambulancias.clear();
    brigadas.clear();
    incidentes.clear();
}

// La lista de adyacencia es bidireccional. Las calles de un solo sentido
// solo se toman en cuenta en Kosaraju (campo Arista::unidireccional).
void reconstruirGrafo() {
    grafo.assign(numNodos(), {});
    for (const auto& e : aristas) {
        grafo[e.origen].push_back({e.destino, e.distancia, e.tiempo, e.costo});
        grafo[e.destino].push_back({e.origen, e.distancia, e.tiempo, e.costo});
    }
}

void agregarUbicacion(int id, const string& nombre, const string& tipo) {
    ubicaciones.push_back({id, nombre, tipo});
}

void agregarConexion(int origen, int destino, int distancia, int tiempo,
                     int costo, bool unidireccional = false) {
    aristas.push_back({origen, destino, distancia, tiempo, costo, unidireccional});
    reconstruirGrafo();
}

static vector<string> separar(const string& s, char sep) {
    vector<string> partes;
    string actual;
    stringstream ss(s);
    while (getline(ss, actual, sep)) partes.push_back(actual);
    if (!s.empty() && s.back() == sep) partes.push_back("");
    return partes;
}

bool cargarDatos(const string& ruta, string& error) {
    ifstream f(ruta);
    if (!f) {
        error = "No se pudo abrir el archivo '" + ruta + "'.";
        return false;
    }

    // Respaldo: si el archivo tiene errores se conservan los datos actuales.
    auto uBak = ubicaciones; auto aBak = aristas; auto amBak = ambulancias;
    auto bBak = brigadas; auto iBak = incidentes;
    limpiarDatos();

    string linea;
    int numLinea = 0;
    try {
        while (getline(f, linea)) {
            ++numLinea;
            if (!linea.empty() && linea.back() == '\r') linea.pop_back();
            if (linea.empty() || linea[0] == '#') continue;

            vector<string> c = separar(linea, '|');
            const string& t = c[0];

            if (t == "U" && c.size() == 4) {
                int id = stoi(c[1]);
                if (id != numNodos())
                    throw runtime_error("los ids de ubicaciones deben ser consecutivos desde 0");
                agregarUbicacion(id, c[2], c[3]);
            } else if (t == "C" && (c.size() == 6 || c.size() == 7)) {
                int o = stoi(c[1]), d = stoi(c[2]);
                int km = stoi(c[3]), min = stoi(c[4]), costo = stoi(c[5]);
                if (!idValido(o) || !idValido(d) || o == d)
                    throw runtime_error("conexion con ubicaciones invalidas");
                if (km <= 0 || min <= 0 || costo <= 0)
                    throw runtime_error("los pesos de la conexion deben ser positivos");
                aristas.push_back({o, d, km, min, costo, c.size() == 7 && c[6] == "U"});
            } else if (t == "A" && c.size() == 6) {
                if (!idValido(stoi(c[2]))) throw runtime_error("ambulancia con estacion invalida");
                ambulancias.push_back({c[1], stoi(c[2]), c[3], stoi(c[4]), c[5]});
            } else if (t == "B" && c.size() == 5) {
                if (!idValido(stoi(c[2]))) throw runtime_error("brigada con estacion invalida");
                brigadas.push_back({c[1], stoi(c[2]), c[3], stoi(c[4])});
            } else if (t == "I" && c.size() == 6) {
                if (!idValido(stoi(c[2]))) throw runtime_error("incidente con ubicacion invalida");
                incidentes.push_back({c[1], stoi(c[2]), c[3], c[4], stoi(c[5])});
            } else {
                throw runtime_error("registro no reconocido o incompleto");
            }
        }
        if (ubicaciones.empty()) throw runtime_error("el archivo no tiene ubicaciones");
        reconstruirGrafo();
    } catch (const exception& ex) {
        error = "Error en la linea " + to_string(numLinea) + ": " + ex.what();
        ubicaciones = uBak; aristas = aBak; ambulancias = amBak;
        brigadas = bBak; incidentes = iBak;
        reconstruirGrafo();
        return false;
    }
    return true;
}

// ============================================================
// 3. ENTRADA POR CONSOLA
// ============================================================

int leerEntero(const string& mensaje, int minimo, int maximo) {
    int x;
    while (true) {
        cout << mensaje;
        if (cin >> x) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (x >= minimo && x <= maximo) return x;
        } else {
            if (cin.eof()) {
                cout << "\nFin de la entrada.\n";
                exit(0);
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        cout << "Entrada no valida. Intente de nuevo.\n";
    }
}

void pausa() {
    cout << "\nPresione ENTER para continuar...";
    string s;
    getline(cin, s);
}

// ============================================================
// 4. ALGORITMOS DE RECORRIDO: BFS y DFS
// ============================================================

// BFS: devuelve el orden de visita. "niveles" (opcional) guarda cuantas
// conexiones hay desde el inicio (-1 si no se alcanza).
vector<int> BFS(int inicio, vector<int>* niveles = nullptr) {
    int n = numNodos();
    vector<bool> visitado(n, false);
    vector<int> orden, nivel(n, -1);
    queue<int> q;

    visitado[inicio] = true;
    nivel[inicio] = 0;
    q.push(inicio);

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        orden.push_back(u);
        for (const auto& e : grafo[u]) {
            if (!visitado[e.destino]) {
                visitado[e.destino] = true;
                nivel[e.destino] = nivel[u] + 1;
                q.push(e.destino);
            }
        }
    }
    if (niveles) *niveles = nivel;
    return orden;
}

static void dfsRec(int u, vector<bool>& visitado, vector<int>& orden) {
    visitado[u] = true;
    orden.push_back(u);
    for (const auto& e : grafo[u])
        if (!visitado[e.destino]) dfsRec(e.destino, visitado, orden);
}

vector<int> DFS(int inicio) {
    vector<bool> visitado(numNodos(), false);
    vector<int> orden;
    dfsRec(inicio, visitado, orden);
    return orden;
}

// ============================================================
// 5. CAMINOS MAS CORTOS: Dijkstra y Floyd-Warshall
// ============================================================

struct Ruta {
    bool existe = false;
    int total = 0;              // suma del criterio elegido
    vector<int> camino;         // vertices desde el origen hasta el destino
    int distancia = 0, tiempo = 0;
};

// Dijkstra: sirve porque todos los pesos son positivos.
Ruta Dijkstra(int origen, int destino, Criterio c) {
    int n = numNodos();
    vector<int> dist(n, INF), padre(n, -1);
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;

    dist[origen] = 0;
    pq.push({0, origen});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        if (d != dist[u]) continue;
        for (const auto& e : grafo[u]) {
            int nuevo = d + pesoDe(e, c);
            if (nuevo < dist[e.destino]) {
                dist[e.destino] = nuevo;
                padre[e.destino] = u;
                pq.push({nuevo, e.destino});
            }
        }
    }

    Ruta r;
    if (dist[destino] >= INF) return r;

    r.existe = true;
    r.total = dist[destino];
    for (int v = destino; v != -1; v = padre[v]) r.camino.push_back(v);
    reverse(r.camino.begin(), r.camino.end());

    // Totales de distancia y tiempo a lo largo de la ruta
    for (size_t i = 1; i < r.camino.size(); ++i) {
        int u = r.camino[i - 1], v = r.camino[i];
        const Conexion* mejor = nullptr;
        for (const auto& e : grafo[u])
            if (e.destino == v && (!mejor || pesoDe(e, c) < pesoDe(*mejor, c))) mejor = &e;
        if (mejor) {
            r.distancia += mejor->distancia;
            r.tiempo += mejor->tiempo;
        }
    }
    return r;
}

struct ResultadoFloyd {
    vector<vector<int>> dist;   // INF si no hay camino
    vector<vector<int>> sig;    // siguiente vertice en el camino i -> j
};

// Floyd-Warshall: distancias minimas entre TODOS los pares.
ResultadoFloyd FloydWarshall(Criterio c) {
    int n = numNodos();
    ResultadoFloyd r;
    r.dist.assign(n, vector<int>(n, INF));
    r.sig.assign(n, vector<int>(n, -1));

    for (int i = 0; i < n; ++i) {
        r.dist[i][i] = 0;
        r.sig[i][i] = i;
    }
    for (int u = 0; u < n; ++u)
        for (const auto& e : grafo[u]) {
            int w = pesoDe(e, c);
            if (w < r.dist[u][e.destino]) {
                r.dist[u][e.destino] = w;
                r.sig[u][e.destino] = e.destino;
            }
        }

    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                if (r.dist[i][k] != INF && r.dist[k][j] != INF &&
                    r.dist[i][k] + r.dist[k][j] < r.dist[i][j]) {
                    r.dist[i][j] = r.dist[i][k] + r.dist[k][j];
                    r.sig[i][j] = r.sig[i][k];
                }
    return r;
}

vector<int> rutaFloyd(const ResultadoFloyd& r, int origen, int destino) {
    vector<int> ruta;
    if (r.dist[origen][destino] >= INF) return ruta;
    int actual = origen;
    ruta.push_back(actual);
    while (actual != destino) {
        actual = r.sig[actual][destino];
        if (actual == -1) return {};
        ruta.push_back(actual);
    }
    return ruta;
}

// ============================================================
// 6. KOSARAJU: componentes fuertemente conexas (calles de un sentido)
// ============================================================

// Red dirigida: las calles de un solo sentido van solo origen -> destino;
// las demas se conservan en ambos sentidos.
vector<vector<int>> construirGrafoDirigido() {
    vector<vector<int>> dirigido(numNodos());
    for (const auto& e : aristas) {
        dirigido[e.origen].push_back(e.destino);
        if (!e.unidireccional) dirigido[e.destino].push_back(e.origen);
    }
    return dirigido;
}

static void kosarajuDFS1(int u, const vector<vector<int>>& g, vector<bool>& vis,
                         stack<int>& orden) {
    vis[u] = true;
    for (int v : g[u])
        if (!vis[v]) kosarajuDFS1(v, g, vis, orden);
    orden.push(u);
}

static void kosarajuDFS2(int u, const vector<vector<int>>& gt, vector<bool>& vis,
                         vector<int>& comp) {
    vis[u] = true;
    comp.push_back(u);
    for (int v : gt[u])
        if (!vis[v]) kosarajuDFS2(v, gt, vis, comp);
}

vector<vector<int>> Kosaraju() {
    int n = numNodos();
    vector<vector<int>> g = construirGrafoDirigido();
    vector<vector<int>> gt(n);
    for (int u = 0; u < n; ++u)
        for (int v : g[u]) gt[v].push_back(u);

    vector<bool> vis(n, false);
    stack<int> orden;
    for (int i = 0; i < n; ++i)
        if (!vis[i]) kosarajuDFS1(i, g, vis, orden);

    fill(vis.begin(), vis.end(), false);
    vector<vector<int>> comps;
    while (!orden.empty()) {
        int u = orden.top();
        orden.pop();
        if (!vis[u]) {
            vector<int> comp;
            kosarajuDFS2(u, gt, vis, comp);
            comps.push_back(comp);
        }
    }
    return comps;
}

// ============================================================
// 7. ARBOL DE EXPANSION MINIMA: Kruskal y Prim (peso = costo)
// ============================================================

struct DSU {                    // conjuntos disjuntos para Kruskal
    vector<int> padre, rango;
    explicit DSU(int n) : padre(n), rango(n, 0) { iota(padre.begin(), padre.end(), 0); }
    int find(int x) {
        if (padre[x] != x) padre[x] = find(padre[x]);
        return padre[x];
    }
    bool unir(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (rango[a] < rango[b]) swap(a, b);
        padre[b] = a;
        if (rango[a] == rango[b]) rango[a]++;
        return true;
    }
};

struct ResultadoMST {
    vector<Arista> aristas;
    int total = 0;              // costo total (miles de pesos)
    bool conectado = false;     // true si cubre todos los vertices
};

ResultadoMST Kruskal() {
    vector<Arista> ordenadas = aristas;
    stable_sort(ordenadas.begin(), ordenadas.end(),
                [](const Arista& a, const Arista& b) { return a.costo < b.costo; });

    DSU dsu(numNodos());
    ResultadoMST r;
    for (const auto& e : ordenadas)
        if (dsu.unir(e.origen, e.destino)) {
            r.aristas.push_back(e);
            r.total += e.costo;
        }
    r.conectado = numNodos() > 0 && (int)r.aristas.size() == numNodos() - 1;
    return r;
}

// Prim con seleccion lineal del minimo, O(V^2).
ResultadoMST Prim(int inicio = 0) {
    int n = numNodos();
    vector<int> mejor(n, INF);
    vector<Arista> aristaMejor(n);
    vector<bool> tienePadre(n, false), dentro(n, false);
    mejor[inicio] = 0;

    ResultadoMST r;
    int incluidos = 0;
    for (int paso = 0; paso < n; ++paso) {
        int u = -1;
        for (int i = 0; i < n; ++i)
            if (!dentro[i] && (u == -1 || mejor[i] < mejor[u])) u = i;
        if (u == -1 || mejor[u] >= INF) break;   // el resto no es alcanzable

        dentro[u] = true;
        incluidos++;
        if (tienePadre[u]) {
            r.aristas.push_back(aristaMejor[u]);
            r.total += mejor[u];
        }
        for (const auto& e : grafo[u]) {
            if (!dentro[e.destino] && e.costo < mejor[e.destino]) {
                mejor[e.destino] = e.costo;
                aristaMejor[e.destino] = {u, e.destino, e.distancia, e.tiempo, e.costo, false};
                tienePadre[e.destino] = true;
            }
        }
    }
    r.conectado = (incluidos == n);
    return r;
}

// ============================================================
// 8. ASIGNACION: bipartito, pareo maximo (Kuhn) y hungaro
// ============================================================

// Una brigada puede atender un incidente segun su especialidad.
bool compatibleBrigada(const Brigada& b, const Incidente& e) {
    if (e.tipo == "Incendio") return b.especialidad == "Bomberos";
    if (e.tipo == "Accidente vial") return b.especialidad == "Rescate";
    if (e.tipo == "Emergencia medica") return b.especialidad == "Atencion medica";
    return false;
}

// Una ambulancia atiende incidentes con pacientes si le caben; con 2 o mas
// pacientes se requiere una ambulancia avanzada.
bool compatibleAmbulancia(const Ambulancia& a, const Incidente& e) {
    if (e.tipo == "Incendio") return false;
    if (a.capacidad < e.pacientes) return false;
    if (e.pacientes >= 2 && a.tipo != "Avanzada") return false;
    return true;
}

// Grafo brigadas-incidentes: vertices 0..B-1 son brigadas, B..B+E-1 incidentes.
vector<vector<int>> grafoBrigadasIncidentes() {
    int B = (int)brigadas.size(), E = (int)incidentes.size();
    vector<vector<int>> g(B + E);
    for (int i = 0; i < B; ++i)
        for (int j = 0; j < E; ++j)
            if (compatibleBrigada(brigadas[i], incidentes[j])) {
                g[i].push_back(B + j);
                g[B + j].push_back(i);
            }
    return g;
}

// Verificacion de grafo bipartito: coloreo con 2 colores usando BFS.
bool esBipartito(const vector<vector<int>>& g, vector<int>& color) {
    int n = (int)g.size();
    color.assign(n, -1);
    for (int i = 0; i < n; ++i) {
        if (color[i] != -1) continue;
        queue<int> q;
        q.push(i);
        color[i] = 0;
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : g[u]) {
                if (color[v] == -1) {
                    color[v] = 1 - color[u];
                    q.push(v);
                } else if (color[v] == color[u]) {
                    return false;
                }
            }
        }
    }
    return true;
}

struct ResultadoPareo {
    vector<int> matchIncidente; // brigada asignada a cada incidente (-1 si ninguna)
    vector<int> matchBrigada;   // incidente asignado a cada brigada (-1 si ninguno)
    int tamano = 0;
};

static bool kuhnDFS(int u, const vector<vector<int>>& adj, vector<bool>& vis,
                    vector<int>& matchIncidente) {
    for (int v : adj[u]) {
        if (vis[v]) continue;
        vis[v] = true;
        // Camino incrementable: v esta libre o su pareja puede reasignarse.
        if (matchIncidente[v] == -1 || kuhnDFS(matchIncidente[v], adj, vis, matchIncidente)) {
            matchIncidente[v] = u;
            return true;
        }
    }
    return false;
}

// Pareo maximo (algoritmo de Kuhn).
ResultadoPareo MatchingMaximo() {
    int B = (int)brigadas.size(), E = (int)incidentes.size();
    vector<vector<int>> adj(B);
    for (int i = 0; i < B; ++i)
        for (int j = 0; j < E; ++j)
            if (compatibleBrigada(brigadas[i], incidentes[j])) adj[i].push_back(j);

    ResultadoPareo r;
    r.matchIncidente.assign(E, -1);
    r.matchBrigada.assign(B, -1);
    for (int i = 0; i < B; ++i) {
        vector<bool> vis(E, false);
        if (kuhnDFS(i, adj, vis, r.matchIncidente)) r.tamano++;
    }
    for (int j = 0; j < E; ++j)
        if (r.matchIncidente[j] != -1) r.matchBrigada[r.matchIncidente[j]] = j;
    return r;
}

// Algoritmo hungaro: asignacion de costo minimo. costo es n x m con n <= m.
// Devuelve la columna asignada a cada fila.
vector<int> hungaro(const vector<vector<long long>>& a) {
    int n = (int)a.size();
    if (n == 0) return {};
    int m = (int)a[0].size();
    const long long INFH = (1LL << 60);

    vector<long long> u(n + 1, 0), v(m + 1, 0);
    vector<int> p(m + 1, 0), way(m + 1, 0);

    for (int i = 1; i <= n; ++i) {
        p[0] = i;
        int j0 = 0;
        vector<long long> minv(m + 1, INFH);
        vector<char> usado(m + 1, false);

        do {
            usado[j0] = true;
            int i0 = p[j0], j1 = 0;
            long long delta = INFH;
            for (int j = 1; j <= m; ++j) {
                if (usado[j]) continue;
                long long cur = a[i0 - 1][j - 1] - u[i0] - v[j];
                if (cur < minv[j]) {
                    minv[j] = cur;
                    way[j] = j0;
                }
                if (minv[j] < delta) {
                    delta = minv[j];
                    j1 = j;
                }
            }
            for (int j = 0; j <= m; ++j) {
                if (usado[j]) {
                    u[p[j]] += delta;
                    v[j] -= delta;
                } else {
                    minv[j] -= delta;
                }
            }
            j0 = j1;
        } while (p[j0] != 0);

        do {
            int j1 = way[j0];
            p[j0] = p[j1];
            j0 = j1;
        } while (j0 != 0);
    }

    vector<int> asignacion(n, -1);
    for (int j = 1; j <= m; ++j)
        if (p[j] != 0) asignacion[p[j] - 1] = j - 1;
    return asignacion;
}

struct AsignacionAmbulancias {
    vector<int> incidentes;     // indices de incidentes que requieren ambulancia
    vector<int> ambulancia;     // ambulancia asignada (-1 si no se pudo)
    vector<int> tiempo;         // minutos de traslado
    int asignados = 0;
    int total = 0;              // suma de tiempos
};

// Asigna ambulancias a los incidentes con atencion medica minimizando la
// suma de tiempos de traslado (tiempos calculados con Dijkstra).
AsignacionAmbulancias AsignarAmbulancias() {
    AsignacionAmbulancias r;
    for (int i = 0; i < (int)incidentes.size(); ++i)
        if (incidentes[i].tipo != "Incendio") r.incidentes.push_back(i);

    int n = (int)r.incidentes.size();
    int m = (int)ambulancias.size();
    r.ambulancia.assign(n, -1);
    r.tiempo.assign(n, 0);
    if (n == 0) return r;

    // Costo "grande" (finito) para pares incompatibles. Si hay mas incidentes
    // que ambulancias se agregan columnas ficticias para que n <= columnas.
    const long long GRANDE = 1000000;
    int cols = max(m, n);
    vector<vector<long long>> matriz(n, vector<long long>(cols, GRANDE));

    for (int i = 0; i < n; ++i) {
        const Incidente& e = incidentes[r.incidentes[i]];
        for (int j = 0; j < m; ++j) {
            if (!compatibleAmbulancia(ambulancias[j], e)) continue;
            Ruta ru = Dijkstra(ambulancias[j].estacion, e.ubicacion, TIEMPO);
            if (ru.existe) matriz[i][j] = ru.total;
        }
    }

    vector<int> asign = hungaro(matriz);
    for (int i = 0; i < n; ++i) {
        int j = asign[i];
        if (j >= 0 && j < m && matriz[i][j] < GRANDE) {
            r.ambulancia[i] = j;
            r.tiempo[i] = (int)matriz[i][j];
            r.total += r.tiempo[i];
            r.asignados++;
        }
    }
    return r;
}

// ============================================================
// 9. MENUS Y PRESENTACION DE RESULTADOS
// ============================================================

static string archivoDatos = "data/ciudad.txt";

static void imprimirRuta(const vector<int>& camino) {
    for (size_t i = 0; i < camino.size(); ++i) {
        cout << nombreUbicacion(camino[i]);
        if (i + 1 < camino.size()) cout << " -> ";
    }
}

static int leerUbicacion(const string& mensaje) {
    return leerEntero(mensaje + " (0-" + to_string(numNodos() - 1) + "): ", 0, numNodos() - 1);
}

static Criterio leerCriterio() {
    cout << "\nCriterio:\n1. Menor tiempo (minutos)\n2. Menor distancia (kilometros)\n";
    return leerEntero("Seleccione el criterio: ", 1, 2) == 1 ? TIEMPO : DISTANCIA;
}

static void mostrarDatos() {
    cout << "\n========== UBICACIONES ==========\n";
    for (const auto& u : ubicaciones)
        cout << setw(2) << u.id << " - " << left << setw(25) << u.nombre
             << " [" << u.tipo << "]\n" << right;

    cout << "\n========== CONEXIONES ==========\n";
    for (size_t i = 0; i < aristas.size(); ++i) {
        const Arista& e = aristas[i];
        cout << setw(2) << i + 1 << ". " << nombreUbicacion(e.origen)
             << (e.unidireccional ? " -> " : " <-> ") << nombreUbicacion(e.destino)
             << " | " << e.distancia << " km | " << e.tiempo << " min | $"
             << e.costo << " mil" << (e.unidireccional ? " | UN SENTIDO" : "") << "\n";
    }

    cout << "\n========== AMBULANCIAS ==========\n";
    for (const auto& a : ambulancias)
        cout << a.id << " | " << nombreUbicacion(a.estacion) << " | " << a.tipo
             << " | Capacidad: " << a.capacidad << " | " << a.especialidad << "\n";

    cout << "\n========== BRIGADAS ==========\n";
    for (const auto& b : brigadas)
        cout << b.id << " | " << nombreUbicacion(b.estacion) << " | "
             << b.especialidad << " | Personal: " << b.personal << "\n";

    cout << "\n========== INCIDENTES ==========\n";
    for (const auto& e : incidentes)
        cout << e.id << " | " << nombreUbicacion(e.ubicacion) << " | " << e.tipo
             << " | Prioridad: " << e.prioridad << " | Pacientes: " << e.pacientes << "\n";
}

static void menuRecorridos() {
    cout << "\n===== RECORRIDOS =====\n1. BFS\n2. DFS\n";
    int op = leerEntero("Opcion: ", 1, 2);
    int inicio = leerUbicacion("Ubicacion inicial (use 3, 4 o 5 para una estacion)");

    if (op == 1) {
        vector<int> niveles;
        vector<int> orden = BFS(inicio, &niveles);
        cout << "\nRecorrido BFS desde " << nombreUbicacion(inicio) << ":\n";
        for (int u : orden)
            cout << nombreUbicacion(u) << " (a " << niveles[u] << " conexion(es))\n";
        cout << "Ubicaciones alcanzadas: " << orden.size() << " de " << numNodos() << "\n";
        if ((int)orden.size() < numNodos()) {
            cout << "NO alcanzables (sectores desconectados):\n";
            for (int u = 0; u < numNodos(); ++u)
                if (niveles[u] == -1) cout << "  - " << nombreUbicacion(u) << "\n";
        }
    } else {
        vector<int> orden = DFS(inicio);
        cout << "\nRecorrido DFS desde " << nombreUbicacion(inicio) << ":\n";
        for (int u : orden) cout << nombreUbicacion(u) << "\n";
        cout << "Ubicaciones visitadas: " << orden.size() << " de " << numNodos() << "\n";
    }
}

static void menuKosaraju() {
    auto comps = Kosaraju();
    cout << "\nKOSARAJU: componentes fuertemente conexas (" << comps.size() << ")\n";
    for (size_t k = 0; k < comps.size(); ++k) {
        cout << "Componente " << k + 1 << " (" << comps[k].size() << "): ";
        for (size_t i = 0; i < comps[k].size(); ++i) {
            cout << nombreUbicacion(comps[k][i]);
            if (i + 1 < comps[k].size()) cout << " | ";
        }
        cout << "\n";
    }
    cout << "Calles de un solo sentido consideradas: ";
    bool alguna = false;
    for (const auto& e : aristas)
        if (e.unidireccional) {
            cout << (alguna ? ", " : "") << e.origen << "->" << e.destino;
            alguna = true;
        }
    if (!alguna) cout << "ninguna";
    cout << "\n";
    if (comps.size() > 1)
        cout << "Los sectores en componentes separadas tienen acceso restringido: "
                "no siempre se puede ir y volver entre ellos.\n";
    else
        cout << "Desde cualquier ubicacion se puede llegar a cualquier otra y regresar.\n";
}

static void imprimirRutaCompleta(const Ruta& r, Criterio c) {
    if (!r.existe) {
        cout << "No existe una ruta.\n";
        return;
    }
    cout << "Ruta: ";
    imprimirRuta(r.camino);
    cout << "\nDistancia total: " << r.distancia << " km\n";
    cout << "Tiempo estimado: " << r.tiempo << " minutos\n";
    cout << "Criterio utilizado: " << (c == TIEMPO ? "menor tiempo" : "menor distancia") << ".\n";
}

static void rutaParaAtenderIncidente() {
    auto ests = estaciones();
    if (ests.empty() || incidentes.empty()) {
        cout << "Se necesitan estaciones e incidentes registrados.\n";
        return;
    }
    cout << "\n===== INCIDENTES =====\n";
    for (size_t i = 0; i < incidentes.size(); ++i)
        cout << i + 1 << ". " << incidentes[i].id << " - " << incidentes[i].tipo << " en "
             << nombreUbicacion(incidentes[i].ubicacion) << " | Prioridad: "
             << incidentes[i].prioridad << "\n";
    const Incidente& inc =
        incidentes[leerEntero("Seleccione el incidente: ", 1, (int)incidentes.size()) - 1];

    cout << "\n===== ESTACIONES =====\n";
    for (size_t i = 0; i < ests.size(); ++i)
        cout << i + 1 << ". " << nombreUbicacion(ests[i]) << "\n";
    int origen = ests[leerEntero("Seleccione la estacion de salida: ", 1, (int)ests.size()) - 1];

    Criterio c = leerCriterio();
    cout << "\nDIJKSTRA: " << nombreUbicacion(origen) << " -> " << inc.id << " ("
         << nombreUbicacion(inc.ubicacion) << ")\n";
    imprimirRutaCompleta(Dijkstra(origen, inc.ubicacion, c), c);
}

static void menuRutas() {
    cout << "\n===== RUTAS =====\n";
    cout << "1. Dijkstra: ruta entre dos ubicaciones\n";
    cout << "2. Dijkstra: ruta de una estacion a un incidente\n";
    cout << "3. Floyd-Warshall: ruta entre dos ubicaciones\n";
    int op = leerEntero("Opcion: ", 1, 3);

    if (op == 2) {
        rutaParaAtenderIncidente();
        return;
    }
    int o = leerUbicacion("Origen");
    int d = leerUbicacion("Destino");
    Criterio c = leerCriterio();

    if (op == 1) {
        cout << "\nDIJKSTRA: " << nombreUbicacion(o) << " -> " << nombreUbicacion(d) << "\n";
        imprimirRutaCompleta(Dijkstra(o, d, c), c);
    } else {
        ResultadoFloyd fw = FloydWarshall(c);
        cout << "\nFLOYD-WARSHALL: " << nombreUbicacion(o) << " -> " << nombreUbicacion(d) << "\n";
        if (fw.dist[o][d] >= INF) {
            cout << "No existe una ruta.\n";
        } else {
            cout << "Valor minimo: " << fw.dist[o][d] << (c == TIEMPO ? " minutos" : " km") << "\n";
            cout << "Ruta: ";
            imprimirRuta(rutaFloyd(fw, o, d));
            cout << "\n";
        }
    }
}

static void imprimirMST(const string& titulo, const ResultadoMST& r) {
    cout << "\n" << titulo << "\n";
    for (const auto& e : r.aristas)
        cout << nombreUbicacion(e.origen) << " - " << nombreUbicacion(e.destino)
             << " | $" << e.costo << " mil\n";
    if (!r.conectado)
        cout << "La red NO esta conectada: no se obtuvo un arbol que cubra todas las "
                "ubicaciones (se muestra un bosque).\n";
    cout << "Costo total: $" << r.total << " mil pesos (" << r.aristas.size() << " conexiones)\n";
}

static void menuInfraestructura() {
    cout << "\n===== INFRAESTRUCTURA =====\n1. Kruskal\n2. Prim\n";
    int op = leerEntero("Opcion: ", 1, 2);
    if (op == 1) imprimirMST("KRUSKAL: red de menor costo", Kruskal());
    else imprimirMST("PRIM: red de menor costo", Prim());
}

static void analizarBipartito() {
    vector<int> color;
    bool bip = esBipartito(grafoBrigadasIncidentes(), color);
    cout << "\nGRAFO BIPARTITO: brigadas e incidentes\n";
    cout << (bip ? "El grafo SI es bipartito." : "El grafo NO es bipartito.") << "\n";
    cout << "Conjunto 1 (brigadas): ";
    for (size_t i = 0; i < brigadas.size(); ++i)
        if (color[i] == 0) cout << brigadas[i].id << " ";
    cout << "\nConjunto 2 (incidentes): ";
    for (size_t j = 0; j < incidentes.size(); ++j)
        if (color[brigadas.size() + j] == 1) cout << incidentes[j].id << " ";
    cout << "\n\nConexiones compatibles:\n";
    for (const auto& b : brigadas)
        for (const auto& e : incidentes)
            if (compatibleBrigada(b, e))
                cout << "  " << b.id << " (" << b.especialidad << ") puede atender "
                     << e.id << " (" << e.tipo << ")\n";
}

static void mostrarPareo() {
    ResultadoPareo r = MatchingMaximo();
    int B = (int)brigadas.size(), E = (int)incidentes.size();

    cout << "\nPAREO MAXIMO (KUHN)\n";
    cout << "Asignaciones posibles: " << r.tamano << "\n";
    for (int j = 0; j < E; ++j) {
        if (r.matchIncidente[j] != -1) {
            const Brigada& b = brigadas[r.matchIncidente[j]];
            cout << b.id << " (" << b.especialidad << ") -> " << incidentes[j].id
                 << " (" << incidentes[j].tipo << ")\n";
        } else {
            cout << incidentes[j].id << " (" << incidentes[j].tipo
                 << ") NO tiene brigada asignada (vertice no saturado).\n";
        }
    }
    cout << "Brigadas sin asignar (no saturadas): ";
    bool alguna = false;
    for (int i = 0; i < B; ++i)
        if (r.matchBrigada[i] == -1) {
            cout << brigadas[i].id << " ";
            alguna = true;
        }
    if (!alguna) cout << "ninguna";
    cout << "\nPareo perfecto: " << ((r.tamano == B && B == E) ? "SI" : "NO")
         << " (satura todos los vertices de ambos lados)\n";
    cout << "Todos los incidentes cubiertos: " << (r.tamano == E ? "SI" : "NO") << "\n";
}

static void mostrarHungaro() {
    AsignacionAmbulancias r = AsignarAmbulancias();
    int n = (int)r.incidentes.size();

    cout << "\nALGORITMO HUNGARO: asignacion de ambulancias de costo minimo\n";
    cout << "El costo de asignacion es el tiempo de traslado (Dijkstra).\n";
    for (int i = 0; i < n; ++i) {
        const Incidente& e = incidentes[r.incidentes[i]];
        if (r.ambulancia[i] == -1) {
            cout << e.id << " no pudo asignarse a una ambulancia compatible.\n";
        } else {
            const Ambulancia& a = ambulancias[r.ambulancia[i]];
            cout << a.id << " (" << a.tipo << ") desde " << nombreUbicacion(a.estacion)
                 << " -> " << e.id << " en " << nombreUbicacion(e.ubicacion)
                 << " | " << r.tiempo[i] << " minutos\n";
        }
    }
    cout << "Incidentes con ambulancia: " << r.asignados << " de " << n << "\n";
    cout << "Suma de tiempos de traslado: " << r.total << " minutos\n";
}

static void menuAsignaciones() {
    cout << "\n===== ASIGNACION DE RECURSOS =====\n";
    cout << "1. Grafo bipartito brigadas-incidentes\n";
    cout << "2. Pareo maximo (Kuhn)\n";
    cout << "3. Asignacion de ambulancias (Hungaro)\n";
    int op = leerEntero("Opcion: ", 1, 3);
    if (op == 1) analizarBipartito();
    else if (op == 2) mostrarPareo();
    else mostrarHungaro();
}

// ------------------------------------------------------------
// ATENCION INTEGRAL: encadena los algoritmos para resolver la emergencia
// ------------------------------------------------------------

static void atencionIntegral() {
    int n = numNodos();
    vector<int> ests = estaciones();
    if (ests.empty() || incidentes.empty()) {
        cout << "Se necesitan al menos una estacion y un incidente.\n";
        return;
    }

    cout << "\n=====================================================\n";
    cout << "   ATENCION INTEGRAL DE EMERGENCIAS\n";
    cout << "=====================================================\n";

    // 1. Conectividad con BFS
    cout << "\n[1] Conectividad: ubicaciones alcanzables desde las estaciones (BFS)\n";
    vector<bool> alcanzable(n, false);
    for (int s : ests)
        for (int u : BFS(s)) alcanzable[u] = true;
    bool sectores = false;
    for (int u = 0; u < n; ++u)
        if (!alcanzable[u]) {
            cout << "SECTOR DESCONECTADO: " << nombreUbicacion(u) << "\n";
            sectores = true;
        }
    if (!sectores) cout << "Todas las ubicaciones son alcanzables desde alguna estacion.\n";
    for (const auto& e : incidentes)
        if (!alcanzable[e.ubicacion])
            cout << "ALERTA: " << e.id << " en " << nombreUbicacion(e.ubicacion)
                 << " no es alcanzable desde ninguna estacion.\n";

    // 2. Calles de un solo sentido con Kosaraju
    cout << "\n[2] Calles de un solo sentido (Kosaraju)\n";
    auto scc = Kosaraju();
    cout << "Componentes fuertemente conexas: " << scc.size() << "\n";
    if (scc.size() > 1) {
        size_t mayor = 0;
        for (size_t k = 1; k < scc.size(); ++k)
            if (scc[k].size() > scc[mayor].size()) mayor = k;
        for (size_t k = 0; k < scc.size(); ++k) {
            if (k == mayor) continue;
            cout << "Sector con acceso restringido: ";
            for (int u : scc[k]) cout << nombreUbicacion(u) << " ";
            cout << "\n";
        }
    } else {
        cout << "No hay sectores con acceso restringido.\n";
    }

    // 3. Estacion mas cercana a cada incidente con Dijkstra
    cout << "\n[3] Estacion mas cercana a cada incidente (Dijkstra, tiempo)\n";
    for (const auto& e : incidentes) {
        Ruta mejor;
        int estMejor = -1;
        for (int s : ests) {
            Ruta r = Dijkstra(s, e.ubicacion, TIEMPO);
            if (r.existe && (estMejor == -1 || r.total < mejor.total)) {
                mejor = r;
                estMejor = s;
            }
        }
        cout << e.id << " (" << e.tipo << ", " << nombreUbicacion(e.ubicacion) << "): ";
        if (estMejor == -1) {
            cout << "sin ruta desde ninguna estacion.\n";
        } else {
            cout << nombreUbicacion(estMejor) << " | " << mejor.tiempo << " min, "
                 << mejor.distancia << " km\n    Ruta: ";
            imprimirRuta(mejor.camino);
            cout << "\n";
        }
    }

    // 4. Brigadas con bipartito + Kuhn
    cout << "\n[4] Brigadas: grafo bipartito y pareo maximo (Kuhn)\n";
    vector<int> color;
    cout << "Grafo brigadas-incidentes bipartito: "
         << (esBipartito(grafoBrigadasIncidentes(), color) ? "SI" : "NO") << "\n";
    ResultadoPareo par = MatchingMaximo();
    for (int j = 0; j < (int)incidentes.size(); ++j) {
        cout << incidentes[j].id << ": ";
        if (par.matchIncidente[j] == -1) {
            cout << "SIN brigada compatible disponible.\n";
        } else {
            const Brigada& b = brigadas[par.matchIncidente[j]];
            cout << b.id << " (" << b.especialidad << ") desde " << nombreUbicacion(b.estacion) << "\n";
        }
    }
    cout << "Incidentes cubiertos por brigadas: " << par.tamano << " de " << incidentes.size() << "\n";

    // 5. Ambulancias con hungaro y hospital con Floyd-Warshall
    cout << "\n[5] Ambulancias (Hungaro) y hospital destino (Floyd-Warshall)\n";
    AsignacionAmbulancias amb = AsignarAmbulancias();
    ResultadoFloyd fw = FloydWarshall(DISTANCIA);
    vector<int> hospitales = centrosMedicos();
    for (size_t i = 0; i < amb.incidentes.size(); ++i) {
        const Incidente& e = incidentes[amb.incidentes[i]];
        cout << e.id << " (" << e.tipo << ", " << e.pacientes << " paciente(s)): ";
        if (amb.ambulancia[i] == -1) {
            cout << "SIN ambulancia compatible.\n";
            continue;
        }
        const Ambulancia& a = ambulancias[amb.ambulancia[i]];
        cout << a.id << " (" << a.tipo << ") desde " << nombreUbicacion(a.estacion)
             << " | llega en " << amb.tiempo[i] << " min\n";

        int hMejor = -1;
        for (int h : hospitales)
            if (fw.dist[e.ubicacion][h] < INF &&
                (hMejor == -1 || fw.dist[e.ubicacion][h] < fw.dist[e.ubicacion][hMejor]))
                hMejor = h;
        if (hMejor == -1) {
            cout << "    No hay hospital alcanzable.\n";
        } else {
            cout << "    Traslado a " << nombreUbicacion(hMejor) << " ("
                 << fw.dist[e.ubicacion][hMejor] << " km): ";
            imprimirRuta(rutaFloyd(fw, e.ubicacion, hMejor));
            cout << "\n";
        }
    }
    cout << "Incidentes con ambulancia: " << amb.asignados << " de " << amb.incidentes.size()
         << " | Suma de tiempos: " << amb.total << " min\n";

    // 6. Infraestructura con Kruskal y Prim
    cout << "\n[6] Red de comunicacion de menor costo (Kruskal / Prim)\n";
    ResultadoMST k = Kruskal();
    ResultadoMST p = Prim();
    int costoActual = 0;
    for (const auto& e : aristas) costoActual += e.costo;
    cout << "Costo de la red completa actual: $" << costoActual << " mil\n";
    cout << "Kruskal: $" << k.total << " mil (" << k.aristas.size() << " conexiones)\n";
    cout << "Prim:    $" << p.total << " mil (" << p.aristas.size() << " conexiones)\n";
    if (k.conectado)
        cout << "Ahorro respecto a la red completa: $" << costoActual - k.total << " mil\n";
    else
        cout << "No se pudo formar un arbol que cubra toda la ciudad (la red esta desconectada).\n";

    // 7. Conclusiones
    cout << "\n[7] Resultado y recomendaciones\n";
    bool todoBien = true;
    if (par.tamano < (int)incidentes.size()) {
        cout << "- Faltan brigadas compatibles: considere asignar mas personal o brigadas.\n";
        todoBien = false;
    }
    if (amb.asignados < (int)amb.incidentes.size()) {
        cout << "- Faltan ambulancias compatibles (capacidad o rutas): considere reforzar la flota.\n";
        todoBien = false;
    }
    if (sectores) {
        cout << "- Hay sectores desconectados: construya conexiones hacia ellos.\n";
        todoBien = false;
    }
    if (scc.size() > 1) {
        cout << "- Hay sectores con acceso restringido por calles de un solo sentido: "
                "considere habilitar doble sentido.\n";
        todoBien = false;
    }
    if (todoBien) cout << "- Todos los incidentes tienen recursos y rutas asignados.\n";
}

// ------------------------------------------------------------
// Modificacion de datos (para simular cambios en la ciudad)
// ------------------------------------------------------------

static void menuModificar() {
    cout << "\n===== MODIFICAR DATOS =====\n";
    cout << "1. Bloquear una conexion (eliminarla)\n";
    cout << "2. Cambiar distancia, tiempo y costo de una conexion\n";
    cout << "3. Mover un incidente a otra ubicacion\n";
    cout << "4. Recargar los datos originales desde el archivo\n";
    int op = leerEntero("Opcion: ", 1, 4);

    if (op == 4) {
        string error;
        if (cargarDatos(archivoDatos, error)) cout << "Datos recargados desde " << archivoDatos << ".\n";
        else cout << error << "\nSe conservan los datos actuales.\n";
        return;
    }

    if (op == 3) {
        for (size_t i = 0; i < incidentes.size(); ++i)
            cout << i + 1 << ". " << incidentes[i].id << " - " << incidentes[i].tipo << " en "
                 << nombreUbicacion(incidentes[i].ubicacion) << "\n";
        int i = leerEntero("Incidente a mover: ", 1, (int)incidentes.size());
        incidentes[i - 1].ubicacion = leerUbicacion("Nueva ubicacion");
        cout << "Incidente actualizado.\n";
        return;
    }

    for (size_t i = 0; i < aristas.size(); ++i)
        cout << setw(2) << i + 1 << ". " << nombreUbicacion(aristas[i].origen) << " - "
             << nombreUbicacion(aristas[i].destino) << " | " << aristas[i].distancia << " km | "
             << aristas[i].tiempo << " min | $" << aristas[i].costo << " mil\n";
    int i = leerEntero("Numero de la conexion: ", 1, (int)aristas.size());

    if (op == 1) {
        aristas.erase(aristas.begin() + (i - 1));
        cout << "Conexion bloqueada.\n";
    } else {
        aristas[i - 1].distancia = leerEntero("Nueva distancia (km, 1-1000): ", 1, 1000);
        aristas[i - 1].tiempo = leerEntero("Nuevo tiempo (minutos, 1-1000): ", 1, 1000);
        aristas[i - 1].costo = leerEntero("Nuevo costo (miles de pesos, 1-100000): ", 1, 100000);
        cout << "Conexion actualizada.\n";
    }
    reconstruirGrafo();
    cout << "Vuelva a ejecutar los algoritmos para ver como cambia la solucion.\n";
}

[[maybe_unused]] static void menuPrincipal() {
    int opcion;
    do {
        cout << "\n===============================================\n";
        cout << " SISTEMA INTELIGENTE DE ATENCION DE EMERGENCIAS\n";
        cout << "===============================================\n";
        cout << "1. Consultar datos de la ciudad\n";
        cout << "2. Recorridos (BFS / DFS)\n";
        cout << "3. Calles de un solo sentido (Kosaraju)\n";
        cout << "4. Rutas de emergencia (Dijkstra / Floyd-Warshall)\n";
        cout << "5. Infraestructura (Kruskal / Prim)\n";
        cout << "6. Asignacion de recursos (Bipartito / Kuhn / Hungaro)\n";
        cout << "7. ATENCION INTEGRAL DE EMERGENCIAS\n";
        cout << "8. Modificar datos\n";
        cout << "0. Salir\n";

        opcion = leerEntero("Seleccione una opcion: ", 0, 8);

        switch (opcion) {
            case 1: mostrarDatos(); break;
            case 2: menuRecorridos(); break;
            case 3: menuKosaraju(); break;
            case 4: menuRutas(); break;
            case 5: menuInfraestructura(); break;
            case 6: menuAsignaciones(); break;
            case 7: atencionIntegral(); break;
            case 8: menuModificar(); break;
            case 0: cout << "\nGracias por utilizar el sistema.\n"; break;
        }
        if (opcion != 0) pausa();
    } while (opcion != 0);
}

// ============================================================
// 10. PROGRAMA PRINCIPAL
// ============================================================
#ifndef SIN_MAIN   // las pruebas definen SIN_MAIN para reutilizar este archivo
int main(int argc, char* argv[]) {
    string ruta = (argc > 1) ? argv[1] : "data/ciudad.txt";
    string error;
    bool ok = cargarDatos(ruta, error);
    if (!ok) {   // por si se ejecuta desde una subcarpeta
        string error2;
        if (cargarDatos("../" + ruta, error2)) {
            ruta = "../" + ruta;
            ok = true;
        }
    }
    if (!ok) {
        cout << error << "\nEjecute el programa desde la carpeta del proyecto "
                         "(la que contiene la carpeta data).\n";
        return 1;
    }
    archivoDatos = ruta;
    cout << "Datos cargados desde " << archivoDatos << ".\n";
    menuPrincipal();
    return 0;
}
#endif
