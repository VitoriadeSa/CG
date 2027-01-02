# BikeTrail

Trabalho final de Computação Gráfica: simulação interativa de um trilho de BTT sobre terreno real na zona da Covilhã (C++ e OpenGL Core).

## Instalação de dependências

Fedora:

    sudo dnf install gcc-c++ make glfw-devel glew-devel glm-devel

Ubuntu / Debian:

    sudo apt install g++ make libglfw3-dev libglew-dev libglm-dev

As bibliotecas auxiliares `tiny_obj_loader.h` e `stb_image.h` já se encontram incluídas em `include/`.

## Compilação e execução

    make clean
	make
	./bin/biketrail

## Controlos
| Tecla / Entrada | Ação |
|---|---|
| `C` | Alternar câmara (livre, 1.ª pessoa, 3.ª pessoa) |
| `X` / `Z` | Aproximar / afastar zoom |
| `F` / `G` / `H` / `J` | Dia / Pôr do Sol / Noite / Nascer do Sol |
| `Esc` | Sair |
| `Setas` (Câmara 1 — livre) | Avançar, recuar e rodar |
| `Espaço` (Câmaras 2 e 3 — bicicleta) | Começar a pedalar |
| `S` (Câmaras 2 e 3 — bicicleta) | Travar (manter premido) |
| `Shift` (Câmaras 2 e 3 — bicicleta) | Sprint |
| `A` / `D` (Câmaras 2 e 3 — bicicleta) | Virar |
| `Rato` (Câmara 2 — 1.ª pessoa) | Olhar em volta |

A dinâmica reage ao declive do percurso: o ciclista perde ritmo a subir e ganha embalo a descer.

## Dados do terreno
- Fonte: Copernicus DEM GLO-30 (alternativa adotada perante indisponibilidade do portal da DGT).
- Área: latitude `40.25` a `40.31`, longitude `-7.58` a `-7.50` (aprox. `6,8 x 6,7 km`).
- Resolução: `228 x 224` amostras (1 por 30 m), cotas entre `440 m` e `1754 m`.
- Tipo de modelo: modelo digital de superfície, pelo que as elevações incluem vegetação e construções.
- Ficheiros: `data/heightmap.png` (mapa de alturas de 16 bits) e `data/terrain.txt` (espaçamento, cota mínima e máxima).

Os dados convertidos já vêm incluídos no repositório; os passos seguintes só são necessários para regenerar o terreno. Requer `gdal` (`gdal-bin` no Ubuntu) e `python3`:

    T=Copernicus_DSM_COG_10_N40_00_W008_00_DEM
    curl -f -o /tmp/tile.tif https://copernicus-dem-30m.s3.amazonaws.com/$T/$T.tif
    gdalwarp -overwrite -t_srs EPSG:3763 -tr 30 30 -r bilinear -te_srs EPSG:4326 -te -7.58 40.25 -7.50 40.31 /tmp/tile.tif /tmp/serra.tif
    SPACING=30 bash tools/convert.sh /tmp/serra.tif

Atribuição : produzido com dados Copernicus WorldDEM-30 © DLR e.V. 2010–2014 e © Airbus Defence and Space GmbH 2014–2018, disponibilizados no âmbito do programa COPERNICUS pela União Europeia e pela ESA; todos os direitos reservados.

## Trilha
O percurso em `data/trail.txt` acompanha uma estrada traçada a partir de coordenadas do Google Maps. Cada linha contém `u v`, de `0` a `1`, medidos a partir do canto superior esquerdo do *heightmap*.

## Estrutura do projeto
```text
main/
├── Makefile                    # Compilação e execução do projeto
├── README.md                   # Documentação geral, controlos e notas técnicas
├── bin/
│   ├── biketrail               # Executável principal
│   └── biketrail.bin           # Binário auxiliar gerado
├── data/
│   ├── heightmap.png           # Mapa de elevação em tons de cinza (16 bits)
│   ├── terrain.txt             # Metadados do terreno (espaçamento, mín./máx.)
│   ├── trail.txt               # Pontos (u, v) que definem o trilho
│   └── models/
│       ├── cyclist.mtl         # Materiais do modelo do ciclista
│       ├── cyclist.obj         # Malha 3D do ciclista
│       ├── cyclist_gear.png    # Textura do equipamento do ciclista
│       ├── pine_tree.mtl       # Materiais do modelo do pinheiro
│       ├── pine_tree.obj       # Malha 3D do pinheiro
│       └── pine_tree.png       # Textura do pinheiro
├── include/
│   ├── tiny_obj_loader.h       # Carregamento de modelos OBJ/MTL
│   └── stb/
│       └── stb_image.h         # Carregamento de texturas (PNG/JPG)
├── shaders/
│   ├── basic.frag              # Fragment shader base
│   ├── basic.vert              # Vertex shader base
│   ├── cyclist.frag            # Fragment shader do ciclista
│   ├── cyclist.vert            # Vertex shader do ciclista
│   ├── normals.comp            # Compute shader para cálculo de normais
│   ├── sky.frag                # Fragment shader do skybox/céu
│   ├── sky.vert                # Vertex shader do skybox/céu
│   ├── terrain.frag            # Fragment shader do terreno
│   ├── terrain.vert            # Vertex shader do terreno
│   ├── trail.comp              # Compute shader para o trilho
│   ├── tree.frag               # Fragment shader das árvores
│   ├── tree.vert               # Vertex shader das árvores
│   └── tree_cull.comp          # Compute shader para culling de árvores
├── src/
│   ├── main.cpp                # Ciclo principal, janela OpenGL e controlos
│   ├── bike/
│   │   └── Cyclist.h           # Lógica e modelo do ciclista
│   ├── camera/
│   │   ├── Camera.cpp          # Implementação das câmaras
│   │   └── Camera.h            # Declaração das câmaras (livre, 1.ª e 3.ª pessoa)
│   ├── input/
│   │   ├── Input.cpp           # Implementação da leitura de teclado e rato
│   │   └── Input.h             # Declaração do módulo de entrada
│   ├── render/
│   │   ├── Environment.h       # Gestão de ambiente e iluminação
│   │   └── Shader.h            # Compilação e ligação de shaders
│   ├── terrain/
│   │   ├── Compute.h           # Utilitários para compute shaders
│   │   ├── Skybox.h            # Gestão do skybox
│   │   ├── Terrain.cpp         # Implementação da malha e carregamento do terreno
│   │   ├── Terrain.h           # Declaração do terreno
│   │   └── Textures.h          # Carregamento e gestão de texturas
│   ├── trail/
│   │   ├── Spline.h            # Interpolação da curva spline
│   │   ├── Trail.cpp           # Implementação do percurso
│   │   └── Trail.h             # Declaração do trilho
│   └── trees/
│       └── Trees.h             # Gestão e otimização das árvores
└── tools/
    └── convert.sh              # Conversão de dados geográficos para o terreno
```
## Compatibilidade OpenGL
O `main.cpp` solicita OpenGL 4.3 Core devido aos *compute shaders* (`shaders/trail.comp` e `shaders/normals.comp`, com SSBOs e *image load/store*). Em ambientes limitados a OpenGL 4.1 (por exemplo, certas configurações de WSL com Intel Iris Xe), a execução nativa dos *compute shaders* não está disponível sem adaptação.
