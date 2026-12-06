# SimulatedCanOpen

[![CI](https://github.com/tasa95/simulated-canopen/actions/workflows/ci.yml/badge.svg)](https://github.com/tasa95/simulated-canopen/actions/workflows/ci.yml)

Bibliothèque C++17 qui simule un **nœud esclave CANopen** sur SocketCAN (Linux). Elle sert à écrire des
tests unitaires et des tests de bout en bout d'un maître CANopen sans matériel réel : le nœud simulé
répond sur un bus CAN (réel ou virtuel `vcan`) comme le ferait un équipement, et le test observe
toutes les trames reçues.

> **Statut : en cours de refactoring.** L'API peut encore changer (abstraction du transport CAN,
> dictionnaire d'objets configurable, tests unitaires GoogleTest).

## Fonctionnalités

| Fonction | CANopen | COB-ID |
|---|---|---|
| Trame de boot-up au démarrage | NMT error control | `0x700 + nodeID`, data `00` |
| Heartbeat périodique (état NMT courant) | NMT error control | `0x700 + nodeID` |
| Changement d'état NMT (Operational, Pre-operational, Stopped) | NMT | `0x000` |
| Réponses SDO d'initialisation : heartbeat producteur `1017h`, device type `1000h`, identité `1018h` sous-index 1 à 3 | SDO | requête `0x600 + nodeID`, réponse `0x580 + nodeID` |
| Diffusion de chaque trame reçue (SDO, PDO, NMT, erreur) aux observateurs | – | – |

## Prérequis

- Linux avec SocketCAN (module `vcan` pour un bus virtuel)
- CMake ≥ 3.14, un compilateur C++17 (GCC ou Clang), Ninja (optionnel)
- `can-utils` pour `cansend` et `candump` (optionnel, utile pour les tests manuels)

```bash
# Fedora
sudo dnf install cmake ninja-build gcc-c++ can-utils
# Debian / Ubuntu
sudo apt install cmake ninja-build g++ can-utils
```

## Compilation

Le `Makefile` racine pilote CMake : `make help` liste toutes les cibles.

```bash
make            # configure (si besoin) et compile dans build/
make release    # compile en Release dans build-release/
make rebuild    # repart de zéro
make lint       # vérifie la convention de nommage (clang-tidy, voir .clang-tidy)
```

Ou directement avec CMake :

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

Le build génère `build/compile_commands.json`, que clangd (VS Code) utilise automatiquement.

## Essayer sur un bus virtuel

```bash
sudo make vcan-up     # crée et active vcan0 (doit être lancé avec sudo)
make candump          # terminal 1 : affiche les trames du bus
make run              # terminal 2 : lance le nœud simulé (node ID 0x10)
make send-sdo         # terminal 3 : envoie 610#2F00100000000000
```

Le nœud répond `590#6000100000000000` et l'exemple se termine avec succès. `sudo make vcan-down`
supprime l'interface. Les cibles qui demandent root vérifient l'UID et s'arrêtent si elles ne sont
pas lancées avec `sudo`.

## Utilisation dans un projet

### Intégration CMake

```cmake
add_subdirectory(SimulatedCanOpen)
target_link_libraries(my_tests PRIVATE SIMULATED_CAN_OPEN)
```

L'exemple n'est compilé que lorsque SimulatedCanOpen est le projet principal
(option `SIMULATED_CAN_OPEN_BUILD_EXAMPLE`).

### Observer les trames reçues

```cpp
#include "simulated_canopen.hpp"
#include "eframe_event.hpp"
#include "sdoframe_receivedevent.hpp"

class MyTestObserver : public ISimulatedCanOpenObserver {
public:
    void Update(std::shared_ptr<ISimulatedCanOpenEvent> event) override {
        if (event->GetType() == FrameEventToInteger(FrameEvent::kSdo)) {
            auto* sdo = dynamic_cast<SdoFrameReceivedEvent*>(event.get());
            // sdo->GetData() : les 8 octets, sdo->GetFrameCanId() : 0x600 (requête) ou 0x580 (réponse)
        }
    }
};

auto node = std::make_shared<SimulatedCanOpen>("vcan0", 0x10);  // interface, node ID
MyTestObserver observer;
node->Attach(&observer);
node->Start();          // boot-up, puis threads heartbeat et lecture
// ... scénario de test ...
node->Stop();
node->Detach(&observer);
```

`Update()` est appelé depuis le thread de lecture : protéger les données partagées avec le thread
du test (voir [`example/app_example.cpp`](example/app_example.cpp), qui utilise un `std::mutex` et une
`std::promise` pour attendre une trame précise).

## Tests

| Type | Commande | Description |
|---|---|---|
| Bout en bout | `make e2e` | Lance l'exemple sur `vcan0`, vérifie la trame de boot-up, envoie une requête SDO et vérifie la réponse ([`scripts/e2e_smoke.sh`](scripts/e2e_smoke.sh)). Nécessite `sudo make vcan-up`. |
| Unitaires | à venir | GoogleTest + CTest, avec un transport CAN en mémoire. |

## Intégration continue

Le workflow [`.github/workflows/ci.yml`](.github/workflows/ci.yml) s'exécute à chaque push sur `main`
et sur chaque pull request :

- **build** : GCC et Clang, Debug et Release, avec `-Wall -Wextra -Wpedantic -Werror` ;
- **lint** : convention de nommage Google vérifiée par clang-tidy (`make lint`, voir [`.clang-tidy`](.clang-tidy)) ;
- **e2e** : *désactivé en CI pour l'instant* (job commenté). Le noyau des runners GitHub n'a pas de
  paquet `linux-modules-extra` correspondant, donc le module `vcan` n'y est pas disponible.
  Lancer ces tests en local avec `sudo make vcan-up && make e2e`.

Toutes les étapes tournent dans l'image définie par [`docker/Dockerfile`](docker/Dockerfile)
(Ubuntu 24.04, CMake, Ninja, GCC, Clang, clang-tidy, can-utils). Pour les tests e2e, le module noyau `vcan`
doit être chargé sur l'hôte, car un conteneur partage le noyau de l'hôte. Pour reproduire la CI en
local (`podman` s'utilise de la même façon) :

```bash
docker build -t simulated-canopen-ci -f docker/Dockerfile .
docker run --rm -v "$PWD":/src -w /src simulated-canopen-ci make

# e2e : le module vcan doit être chargé sur l'hôte (sudo modprobe vcan)
docker run --rm --cap-add=NET_ADMIN -v "$PWD":/src -w /src simulated-canopen-ci \
    sh -c 'make vcan-up && make e2e'
```

## Structure du projet

```
abstract/            interfaces Observer / Subject / Event
events/              événements par type de trame (SDO, PDO, NMT, erreur) et enums CANopen
simulated_canopen.*  API publique du nœud simulé (façade pimpl, seul en-tête à inclure)
internal/            implémentation, non exposée aux utilisateurs :
  simulated_canopen_impl.*           socket CAN, boot-up, heartbeat, lecture des trames
  simulated_canopen_core_listener.*  réponses du nœud (états NMT, SDO d'initialisation)
simulated_canopen_subject.*        liste des observateurs
unique_fd.*                        RAII d'un descripteur de fichier (socket CAN, eventfd)
example/             application d'exemple utilisée par le test e2e
scripts/             scripts de test
```

## Limitations connues

- Valeurs des réponses SDO codées en dur (vendor ID `0x12345678`, etc.).
- Le node ID cible des commandes NMT n'est pas vérifié : le nœud réagit à toutes les commandes NMT.

## Licence

Distribué sous licence MIT : voir [`LICENSE`](LICENSE).
