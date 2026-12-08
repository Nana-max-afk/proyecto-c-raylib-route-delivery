# Sistema de Delivery y Rutas de Entrega - Optimizador Dijkstra (Raylib + C++17)

Aplicación interactiva de optimización logística y ruteo de envíos urbanos desarrollada en **C++17 moderno** y renderizada en tiempo real mediante la librería gráfica **Raylib**.

---

## 📋 Características Principales

1. **Estructura de Grafos Ponderados No Dirigidos**:
   - Modelado con listas de adyacencia de alta eficiencia: `std::vector<std::vector<Arista>>`.
   - 7 puntos neurálgicos urbanos:
     - `[0]` **Depósito Central** (Hub Logístico Principal / Origen Fijo)
     - `[1]` **Zona Norte** (Área Residencial)
     - `[2]` **Centro Comercial** (Distrito de Retail y Tiendas)
     - `[3]` **Zona Este** (Parque Empresarial y Tecnológico)
     - `[4]` **Zona Sur** (Distrito Financiero y Hoteles)
     - `[5]` **Zona Sudoeste** (Complejo Hospitalario)
     - `[6]` **Zona Oeste** (Terminal de Cargas y Envíos)
   - Conexiones radiales y vías perimetrales con distancias reales en kilómetros ($km$) y nombres de calles/avenidas.

2. **Algoritmo de Dijkstra con Cola de Prioridad**:
   - Implementado con `std::priority_queue` (`std::greater`), garantizando una complejidad asintótica óptima de $\mathcal{O}((V + E) \log V)$.
   - Cálculo dinámico de la ruta más corta desde el origen fijo hacia cualquier destino seleccionado.
   - Demuestra escenarios donde la ruta con paradas intermedias es más rápida que el trayecto directo (ej. para **Zona Este**, la ruta `0 -> 2 -> 3` tiene $6.2\text{ km}$, superando la autopista directa de $7.5\text{ km}$).

3. **Interfaz Gráfica 2D con Raylib**:
   - Lienzo urbano estilizado con cuadrícula de coordenadas y nodos identificados con círculos, IDs y etiquetas legibles.
   - Panel lateral de comando con botones interactivos para seleccionar el destino.
   - Selector interactivo con el mouse (clic sobre los botones o directamente sobre los nodos del mapa) y teclado numérico (`[1]` al `[6]`).

4. **Simulación Visual Interactiva de Entrega**:
   - **Iluminación Dinámica**: Las aristas pertenecientes a la ruta óptima se iluminan con un efecto de resplandor neón en **verde brillante**, mientras que las rutas alternativas se atenúan en un tono gris-azulado discreto.
   - **Badges de Distancia**: Indicadores numéricos en el punto medio de cada tramo vial indicando los kilómetros.
   - **Cadete Animado**: Un vehículo de delivery recorre físicamente el trayecto óptimo a velocidad constante con animación suave e interpolada.
   - **Panel de Métricas**:
     - Distancia total acumulada en kilómetros.
     - Tiempo estimado de viaje a una velocidad media urbana de $40\text{ km/h}$.
     - Desglose cronológico paso a paso (calle por calle y zona por zona).

---

## 📂 Estructura del Proyecto

```
proyectoC++/
│
├── include/
│   ├── Grafo.h            # Definición de estructuras (Arista, Nodo, RutaDetallada) y clase Grafo
│   └── Visualizador.h     # Motor de renderizado 2D, interfaz de usuario y eventos Raylib
│
├── src/
│   ├── Grafo.cpp          # Implementación de Dijkstra y gestión de adyacencia
│   ├── Visualizador.cpp   # Lógica gráfica, dibujo de conexiones iluminadas y panel GUI
│   └── main.cpp           # Topología de la ciudad, inicialización y ciclo principal
│
├── raylib/                # Librería Raylib precompilada (incluida en el proyecto)
├── build.bat              # Script de compilación automática para Windows (MSVC)
├── Ejecutar_Delivery.bat  # Acceso directo para ejecutar la aplicación
├── CMakeLists.txt         # Configuración moderna multiplataforma con CMake
├── Makefile               # Makefile para compilación con g++ / MinGW / Linux / macOS
└── README.md              # Documentación técnica
```

---

## 🛠️ Instrucciones de Compilación y Ejecución

### Opción 1: Windows (Compilación Automática con MSVC - Recomendada)
El proyecto incluye un script preparado para detectar automáticamente Visual Studio 2022 (Build Tools, Community, Professional o Enterprise):

1. Abre una consola en la carpeta del proyecto.
2. Ejecuta:
   ```cmd
   build.bat
   ```
3. Ejecuta la aplicación resultante:
   ```cmd
   SistemaDelivery.exe
   ```
   *(o haz doble clic sobre `Ejecutar_Delivery.bat`)*

---

### Opción 2: Compilación con GCC / MinGW (`g++`)
Si dispones del compilador MinGW-w64 o ejecutas en Linux/macOS:

**Comando en Windows (MinGW):**
```bash
g++ -std=c++17 src/main.cpp src/Grafo.cpp src/Visualizador.cpp -Iinclude -lraylib -lopengl32 -lgdi32 -lwinmm -O2 -o SistemaDelivery.exe
```

**Comando en Linux (Ubuntu / Debian):**
```bash
# Instalar dependencias si no se tienen:
sudo apt install libraylib-dev

# Compilar:
g++ -std=c++17 src/main.cpp src/Grafo.cpp src/Visualizador.cpp -Iinclude -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -O2 -o SistemaDelivery
./SistemaDelivery
```

---

### Opción 3: Compilación con CMake (Multiplataforma)
El archivo `CMakeLists.txt` detecta la versión local de Raylib o la descarga automáticamente mediante `FetchContent` si no está en el sistema:

```bash
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

---

## 🎮 Controles de la Interfaz

| Acción | Control |
| :--- | :--- |
| **Alternar Modo (Origen / Destino)** | Botones superiores del panel derecho o tecla `[TAB]` |
| **Elegir Ubicación de Origen o Destino** | Clic en cualquier ubicación del panel o directamente sobre un nodo (`0` a `6`) |
| **Fijar Origen Rápido** | Clic derecho sobre cualquier nodo del mapa |
| **Atajo Numérico** | Teclas `[0]` al `[6]` (asigna según el modo activo) |
| **Ver Exploración Dijkstra Paso a Paso** | Tecla `[R]` (muestra cómo se evalúan nodos y aristas antes de iluminar la ruta óptima) |
| **Reiniciar Cadete** | Tecla `[ESPACIO]` |
| **Pausar Simulación** | Tecla `[P]` |
| **Cerrar Aplicación** | Tecla `[ESC]` o botón de cerrar ventana |
