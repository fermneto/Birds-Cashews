# Diagrama de classes

Modelagem UML das classes do Birds&Cashews, feita a partir do código da `main`.

## Diagrama geral

![Diagrama de classes](uml_classes.png)

As principais classes de cada módulo, com atributos, métodos e relações. A versão vetorial, que pode ser ampliada sem perder
qualidade, está em [`uml_classes.svg`](uml_classes.svg). A fonte é [`uml_classes.dot`](uml_classes.dot), do Graphviz:

```bash
dot -Tpng -Gdpi=110 docs/uml_classes.dot -o docs/uml_classes.png
dot -Tsvg docs/uml_classes.dot -o docs/uml_classes.svg
```

Notação: `+` público, `-` privado, `{static}` membro estático, `«interface»` classe abstrata pura (só métodos virtuais
puros), `«struct»` tipo só de dados, `«final»` classe que não pode ser herdada.

| Seta | Relação | Em C++ |
|---|---|---|
| Tracejada com triângulo vazio | Implementa a interface | `class BodyInput : public FlightInput` |
| Losango cheio | Composição: a parte vive e morre com o todo | Membro por valor ou `std::unique_ptr` |
| Losango vazio | Agregação: posse compartilhada | `std::shared_ptr` |
| Contínua com ponta | Associação: guarda referência sem ser dono | `T&` ou ponteiro cru |
| Tracejada com ponta | Dependência: usa ou produz | Parâmetro ou retorno de método |

## Diagramas por módulo

Os diagramas abaixo detalham cada parte, incluindo classes que não cabem no geral. Estão em Mermaid, que o GitHub
desenha direto nesta página.

### 1. Visão geral (arquitetura e interfaces)

Quem é dono de quem a partir de `Game`, e quais classes implementam cada interface de `shared/`.

```mermaid
classDiagram
direction TB

class FlightInput {
  <<interface>>
  +poll() FlightControls
  +preview(Mat image) bool
}
class PoseSource {
  <<interface>>
  +latestPose(Mat frame, Pose pose) bool
  +bodyDetected() bool
}
class GameAuthority {
  <<interface>>
  +request(GameEvent e)
  +pollEvents() vector~GameEvent~
  +players() vector~PlayerPublicState~
  +publishLocalPlayer(PlayerPublicState s)
  +playerName(PlayerId id) string
}
class NetSession {
  <<interface>>
  +host(string room) bool
  +join(string address) bool
  +discoverRooms() vector~RoomInfo~
  +leave()
  +lastError() string
}
class VoiceLink {
  <<interface>>
  +sendVoice(VoiceFrame f)
  +receiveVoice() vector~VoiceFrame~
}
class GameplaySource {
  <<interface>>
  +startProfile(string name)
  +saveNow()
  +view() GameplayView
  +drainFeedback() vector~GameplayFeedback~
}
class CashewQuery {
  <<interface>>
  +nearest(vec3 pos, float r) optional~CashewId~
  +positionOf(CashewId id) vec3
}

class Game {
  -GameOptions options_
  +run() int
  +renderTest(string dir) int
  +soakTest(int s) int
  +gameplay() GameplaySource
  +match() NetMatch
}

Game *-- Window
Game *-- World
Game *-- Renderer
Game *-- PlayerBird
Game *-- CashewField
Game *-- NetMatch
Game *-- GameplaySession : unique_ptr
Game *-- NpcEcosystem
Game *-- FlightInput : unique_ptr
Game *-- GameUi : unique_ptr
Game *-- VoiceChat : unique_ptr
Game *-- BirdChorus
Game --> PoseSource : observa
Game --> VoiceLink : observa

GameplaySource <|.. GameplaySession
CashewQuery <|.. CashewField
FlightInput <|.. BodyInput
FlightInput <|.. KeyboardInput
FlightInput <|.. CalibratedBodyInput
PoseSource <|.. CalibratedBodyInput

GameAuthority <|.. LocalAuthority
GameAuthority <|.. HostAuthority
GameAuthority <|.. ClientAuthority
GameAuthority <|.. SharedAuthority
VoiceLink <|.. HostAuthority
VoiceLink <|.. ClientAuthority
NetSession <|.. UdpSession
NetSession <|.. NetMatch

GameplaySession *-- GameAuthority : unique_ptr
GameplaySession --> PlayerBird
GameplaySession --> World
GameUi --> GameplaySource
GameUi --> NetSession
GameUi --> PoseSource
VoiceChat --> VoiceLink
NpcEcosystem ..> CashewQuery
NpcEcosystem ..> GameAuthority
```

### 2. Visão computacional e entrada

Da webcam ao comando de voo: `Camera` → `PoseDetector` (YOLOv8n-pose no OpenCV DNN) → `Pose` espelhada → `GestureRecognizer` → `GestureControls` → `FlightControls`.

```mermaid
classDiagram
direction LR

class Camera {
  -int index_
  -VideoCapture capture_
  -thread thread_
  -mutex mutex_
  -Mat frame_
  -atomic~uint64~ sequence_
  -atomic~bool~ running_
  +Camera(int index)
  +start() bool
  +stop()
  +latest(Mat frame, uint64 seq, double stamp) bool
  +framesRead() uint64
  -configure()
  -loop()
}

class PoseDetector {
  -dnn_Net net_
  -vector~string~ outputNames_
  -Pose last_
  -int missedFrames_
  +int kInputSize = 320
  +PoseDetector(string modelPath)
  +detect(Mat frame) Pose
  +letterbox(Mat frame, Point2f scale, Point2f pad)$ Mat
  +keypointFromCell(rawX, rawY, cellX, cellY, stride)$ Point2f
  +restoreCoordinates(Pose pose, Point2f scale, Point2f pad)$
  -decodeScale(Mat box, Mat cls, Mat kpt, int stride, Candidate best)
  -distanceFromBins(float bins) float
  -smooth(Pose current) Pose
}

class Keypoint {
  +Point2f pos
  +float conf
}
class Pose {
  +array~Keypoint,17~ joints
  +bool valid
  +has(int joint, float minConf) bool
  +at(int joint) Point2f
  +mirrored(int width) Pose
}
Pose *-- "17" Keypoint

class GestureState {
  +FlightMode mode
  +float dive, pullUp, stroke
  +float leftWingHeight, rightWingHeight
  +float bank
  +uint32 flapCount
  +float flapStrength
  +ArmSide raisedArm
  +float menuProgress
  +uint32 menuCount
  +ArmSide menuChoice
}

class GestureRecognizer {
  -GestureState state_
  -float scale_
  -deque~WristSample~ wristHistory_
  +update(Pose mirrored, double time) GestureState
  +state() GestureState
  -extract(Pose p, Features f) bool
  -bodyScale(Pose p) float
  -updateFlap(Features f, double t)
  -updateMode(Features f, double t)
  -updateBank(Features f, double dt)
  -updateMenu(Features f, double t)
  -handleMissing(double t, double dt)
  -resetTracking()
}
GestureRecognizer *-- GestureState
GestureRecognizer ..> Pose

class VisionSnapshot {
  +Mat frame
  +Pose pose
  +GestureState gesture
  +uint64 sequence
}
class VisionMetrics {
  +uint64 captured, processed, withPerson, withArms
  +double inferenceMs, latencyMs, worstInferenceMs, seconds
}

class VisionPipeline {
  -thread thread_
  -mutex mutex_
  -double startedAt_
  +VisionPipeline(int camera, string model)
  +start() bool
  +stop()
  +snapshot(VisionSnapshot out, uint64 lastSeq) bool
  +metrics() VisionMetrics
  -loop()
  -process(Mat frame, uint64 seq, double stamp)
  -record(Pose p, double ms, double stamp)
}
VisionPipeline *-- Camera
VisionPipeline *-- PoseDetector
VisionPipeline *-- GestureRecognizer
VisionPipeline *-- VisionSnapshot : latest_
VisionPipeline *-- VisionMetrics : metrics_

class FlightControls {
  +FlightMode mode
  +float bank
  +uint32 flaps
  +float flapStrength
  +ArmSide menuPressed
  +ArmSide raisedArm
  +float menuProgress
  +bool bodyControlled
  +float dive, pullUp, stroke
  +diveAmount() float
}

class GestureControls {
  -uint32 lastFlapCount_
  -uint32 lastMenuCount_
  -double lastSample_
  +read(GestureState g, bool newSample, double now) FlightControls
}
GestureControls ..> GestureState
GestureControls ..> FlightControls

class FlightInput {
  <<interface>>
  +poll() FlightControls
  +preview(Mat image) bool
}
class PoseSource {
  <<interface>>
  +latestPose(Mat frame, Pose pose) bool
  +bodyDetected() bool
}
class BodyInput {
  -VisionSnapshot view_
  -uint64 sequence_
  +start() bool
  +poll() FlightControls
  +preview(Mat image) bool
  +metrics() VisionMetrics
}
class CalibratedBodyInput {
  -VisionSnapshot view_
  -uint64 sequence_
  +start() bool
  +poll() FlightControls
  +preview(Mat image) bool
  +latestPose(Mat frame, Pose pose) bool
  +bodyDetected() bool
}
class KeyboardInput {
  -float bank_
  +poll() FlightControls
  +preview(Mat image) bool
}
class ScriptedPoseSource {
  +setPose(Pose p)
  +latestPose(Mat frame, Pose pose) bool
  +bodyDetected() bool
}

FlightInput <|.. BodyInput
FlightInput <|.. CalibratedBodyInput
FlightInput <|.. KeyboardInput
PoseSource <|.. CalibratedBodyInput
PoseSource <|.. ScriptedPoseSource
BodyInput *-- VisionPipeline
BodyInput *-- GestureControls
CalibratedBodyInput *-- VisionPipeline
CalibratedBodyInput *-- GestureControls

class CalibrationTracker {
  -array~Hold,4~ regions_
  -Hold body_
  +reset()
  +update(Pose p, Size frame, float s, bool newSample)
  +inRegion(CalRegion r, Point2f p)$ bool
  +showsControlJoints(Pose p, Size frame)$ bool
  +complete() bool
  +marksDone() int
  +acceptsGesture(FlightControls c) bool
}
CalibrationTracker ..> Pose
```

### 3. Regras da partida, mundo e entidades

`GameplaySession` aplica as regras da partida sobre o pássaro, os cajus, o ninho, o perfil e o record.

```mermaid
classDiagram
direction TB

class GameplaySource {
  <<interface>>
}
class GameplaySession {
  -PlayerId localPlayer_
  -GameplayView view_
  -bool perched_
  +startProfile(string name)
  +saveNow()
  +view() GameplayView
  +drainFeedback() vector~GameplayFeedback~
  +applyControls(FlightControls c)
  +stepBird(float dt)
  +update(float s)
  +publishLocalPlayer()
  -handleEvent(GameEvent e)
  -land(NestSite site, PlayerId owner)
  -takeOff()
  -buySelected()
  -purchase(Upgrade u) bool
}
class DemoGameplaySource {
  +setView(GameplayView v)
  +push(GameplayFeedback f)
}
GameplaySource <|.. GameplaySession
GameplaySource <|.. DemoGameplaySource

GameplaySession *-- CashewCollector
GameplaySession *-- NestSite
GameplaySession *-- RivalNests
GameplaySession *-- ProfileStore
GameplaySession *-- RecordManager
GameplaySession *-- "0..1" Profile
GameplaySession *-- NestMenu
GameplaySession *-- GameplayView
GameplaySession *-- SkyPlaneEvent
GameplaySession *-- BoundaryWhale
GameplaySession *-- GameAuthority : unique_ptr
GameplaySession --> PlayerBird
GameplaySession --> World

class PlayerBird {
  +kRadius$ float
  +spawn(vec3 pos, float yaw)
  +applyControls(FlightControls c)
  +step(World w, float dt)
  +animate(float dt)
  +flight() FlightModel
  +takeFlap() float
  +takeSolidImpact() float
}
class FlightModel {
  +kCruiseSpeed$ float
  +kCeiling$ float
  -vec3 position_
  -float yaw_, pitch_, roll_, speed_
  +flap(float strength)
  +step(FlightControls c, float dt)
  +applyContact(Contact c) float
  +position() vec3
  +velocity() vec3
}
class FlightStats {
  +float speed
  +float agility
}
class BirdAnimation
PlayerBird *-- FlightModel
PlayerBird *-- BirdAnimation
PlayerBird *-- FlightControls
FlightModel *-- FlightStats
FlightModel ..> FlightControls
PlayerBird ..> World

class World {
  +kBoundaryRadius$ float
  +resolve(vec3 pos, float r) Contact
  +buildMesh() MeshBuilder
  +spawnPoint() vec3
  +island() Island
  +trees() vector~CashewTree~
}
class Island {
  +heightAt(float x, float z) float
  +normalAt(float x, float z) vec3
}
class CashewTree {
  +resolve(vec3 pos, float r, vec3 n) bool
  +appendMesh(MeshBuilder m, Rng r)
}
class ValueNoise {
  +sample(float x, float y) float
  +fractal(float x, float y, int oct) float
}
class Rng {
  +next() uint64
  +unit() float
  +range(float a, float b) float
}
World *-- Island
World *-- "many" CashewTree
Island ..> ValueNoise
CashewTree ..> Rng

class CashewQuery {
  <<interface>>
}
class CashewField {
  +nearest(vec3 p, float r) optional~CashewId~
  +positionOf(CashewId id) vec3
  +advance(float dt)
  +markCollected(CashewId id) bool
  +markRespawned(CashewId id) bool
  +spill(CashewId id, vec3 from, PlayerId by) bool
}
CashewQuery <|.. CashewField
CashewField *-- "many" CashewSpot
CashewField *-- "48" LooseCashew
CashewField --> World

class CashewCollector {
  -int carried_
  +handle(GameEvent e)
  +update(float dt, vec3 pos)
  +unload(int amount) int
  +carried() int
  +freeSpace() int
}
CashewCollector --> CashewField
CashewCollector --> GameAuthority
CashewCollector *-- CargoStats

class NestMenu {
  -NestMenuPage page_
  -int selected_
  +open()
  +close()
  +press(ArmSide side) NestMenuAction
}

class Profile {
  -string name_
  -int coins_
  -int totalDelivered_
  +restored(...)$ Profile
  +level(BirdUpgrade u) int
  +level(NestUpgrade u) int
  +upgrade(BirdUpgrade u) bool
  +upgrade(NestUpgrade u) bool
  +deliverCashews(int d, int stolen) int
  +spendCoins(int amount) bool
}
class ProfileStore {
  +exists(string name) bool
  +list() vector~string~
  +create(string name, uint32 seed) optional~Profile~
  +load(string name) optional~Profile~
  +save(Profile p) bool
}
class RecordManager {
  +record() int
  +holder() string
  +update(string name, int total) bool
}
class WorldStore {
  +load(uint32 seed) WorldState
  +save(WorldState s) bool
}
ProfileStore ..> Profile
ProfileStore ..> KeyValueReader
ProfileStore ..> KeyValueWriter
WorldStore ..> KeyValueReader

class NpcEcosystem {
  +size_t kCount = 22
  +advance(float dt, players, CashewQuery c, GameAuthority a)
  +birds() vector~NpcBird~
  +publicStates() vector~NpcPublicState~
}
class NpcBird {
  +NpcRole role
  +vec3 position, velocity
  +int stage
}
NpcEcosystem *-- "22" NpcBird
NpcEcosystem --> World
NpcEcosystem ..> CashewQuery
NpcEcosystem ..> GameAuthority

class SkyPlaneEvent {
  +handle(GameEvent e)
  +update(float dt, PlayerBird b, players, GameAuthority a, bool perched)
  +stunned() bool
  +incoming() bool
}
class SkyPlane {
  +fromLaunch(GameEvent e)$ SkyPlane
  +chase(vec3 target, float dt) bool
  +fly(float dt)
  +gone() bool
}
class BoundaryWhale {
  +handle(GameEvent e, FlightModel f)
  +update(float s, PlayerBird b, World w, GameAuthority a, bool can)
  +holdsLocal() bool
  +drainCues() vector~WhaleCue~
  +scene() WhaleScene
}
SkyPlaneEvent *-- "many" SkyPlane
BoundaryWhale *-- "many" WhaleAttack
```

### 4. Autoridade, rede e voz

A sessão pede eventos a uma `GameAuthority` e só aplica o que volta confirmado. Sozinho, host ou cliente usam a mesma interface. `HostAuthority` e `ClientAuthority` também transportam a voz.

```mermaid
classDiagram
direction TB

class GameAuthority {
  <<interface>>
  +request(GameEvent e)
  +pollEvents() vector~GameEvent~
  +players() vector~PlayerPublicState~
  +publishLocalPlayer(PlayerPublicState s)
  +playerName(PlayerId id) string
}
class VoiceLink {
  <<interface>>
  +sendVoice(VoiceFrame f)
  +receiveVoice() vector~VoiceFrame~
}
class NetSession {
  <<interface>>
  +host(string room) bool
  +join(string addr) bool
  +discoverRooms() vector~RoomInfo~
  +leave()
  +lastError() string
}

class LocalAuthority {
  -vector~GameEvent~ pending_
  -accept(GameEvent e) bool
}
class HostAuthority {
  <<final>>
  -array~Remote,6~ remotes_
  -set~CashewId~ collected_
  +update(float s)
  +setNpcs(vector npcs)
  +remotePlayers() vector~PlayerId~
  -validate(GameEvent e, bool remote, PlayerId sender) bool
  -confirm(GameEvent e, bool remote, PlayerId sender)
  -sendSnapshot()
  -relayVoice(VoiceFrame f)
}
class ClientAuthority {
  <<final>>
  -ClientStatus status_
  -array~RemoteTrack,6~ players_
  +update(float s)
  +status() ClientStatus
  +npcs() vector~NpcPublicState~
  -handleSnapshot(SnapshotMessage s)
  -sendState()
}
class SharedAuthority {
  <<final>>
  -shared_ptr~GameAuthority~ target_
}

GameAuthority <|.. LocalAuthority
GameAuthority <|.. HostAuthority
GameAuthority <|.. ClientAuthority
GameAuthority <|.. SharedAuthority
VoiceLink <|.. HostAuthority
VoiceLink <|.. ClientAuthority
SharedAuthority o-- GameAuthority : encaminha

LocalAuthority *-- CashewSpill
LocalAuthority *-- SkyPlaneLedger
LocalAuthority *-- WhaleGate
HostAuthority *-- CashewSpill
HostAuthority *-- SkyPlaneLedger
HostAuthority *-- WhaleGate
HostAuthority *-- RemoteTrack
ClientAuthority *-- RemoteTrack
HostAuthority --> UdpSession
ClientAuthority --> UdpSession

class UdpSession {
  <<final>>
  -unique_ptr~State~ state_
  +poll()
  +sendReliable(PeerId to, bytes p) bool
  +sendUnreliable(PeerId to, bytes p) bool
  +pollMessages() vector~Message~
  +pollDatagrams() vector~Message~
}
class NetMatch {
  <<final>>
  -MatchMode mode_
  +update(float s)
  +mode() MatchMode
  +authority() shared_ptr~GameAuthority~
  +voice() VoiceLink
  +localPlayer() PlayerId
}
class FakeNetSession
NetSession <|.. UdpSession
NetSession <|.. NetMatch
NetSession <|.. FakeNetSession
NetMatch *-- UdpSession
NetMatch o-- "0..1" HostAuthority : shared_ptr
NetMatch o-- "0..1" ClientAuthority : shared_ptr

class GameEvent {
  +GameEventType type
  +PlayerId actor
  +PlayerId target
  +CashewId cashew
  +uint8 value
  +vec3 position
}
GameAuthority ..> GameEvent
GameAuthority ..> PlayerPublicState

class VoiceChat {
  +start() bool
  +attach(VoiceLink link, PlayerId local)
  +update(float dt, VoiceListener me, others)
  +localSpeaking() bool
  +setMuted(bool m)
}
class VoiceSender {
  +process(float frame, PlayerId speaker, bool muted) vector~VoiceFrame~
}
class VoiceMixer {
  +receive(VoiceFrame f)
  +setSpatial(PlayerId p, SpatialParams s)
  +render(float stereo)
}
class RemoteVoice {
  +receive(VoiceFrame f)
  +mixInto(float stereo)
}
class NoiseSuppressor {
  -Mat spectrum_, time_, correlation_
  +process(float in, float out, int count)
  +voiceLikely() bool
}
class LoopbackVoiceLink
VoiceLink <|.. LoopbackVoiceLink

VoiceChat *-- VoiceDevices
VoiceChat *-- VoiceSender
VoiceChat *-- VoiceMixer
VoiceChat --> VoiceLink
VoiceSender *-- HighPass
VoiceSender *-- NoiseSuppressor
VoiceSender *-- SpeechDetector
VoiceSender *-- AutoGain
VoiceSender *-- PitchShifter
VoiceSender *-- VoiceEncoder
VoiceMixer *-- "0..8" RemoteVoice : unique_ptr
VoiceMixer *-- Limiter
RemoteVoice *-- JitterBuffer
RemoteVoice *-- VoiceDecoder
RemoteVoice *-- DopplerResampler
```

### 5. Interface e renderização

A interface é desenhada numa `cv::Mat` BGRA (`Canvas`), enviada ao `Renderer` como textura OpenGL sobre o mundo.

```mermaid
classDiagram
direction TB

class GameUi {
  +handleEvent(SDL_Event e)
  +updateMenus(FlightControls c, float s)
  +update(float s)
  +compose(float s) bool
  +overlay() Mat
  +screen() UiScreen
  +attachPoseSource(PoseSource p)
  +setGameplay(GameplaySource g)
}
class UiKit {
  +Canvas canvas
  +UiAssets assets
  +TextPainter text
}
class Canvas {
  -Mat pixels_
  +clear()
  +fill(Rect a, Scalar c, float alpha, int radius)
  +gradient(...)
  +image(Mat bgra, Point p, float opacity)
  +video(Mat bgr, Rect a)
  +line(Point a, Point b, Scalar c, int t)
}
class TextPainter {
  -Ptr~FreeType2~ font_
  -unordered_map~string,Sprite~ cache_
  +draw(Canvas c, string t, Point base, TextStyle s)
  +drawFit(...)
  +wrap(string t, int size, int maxW) vector~string~
}
class UiAssets {
  -vector~Mat~ icons_
  +icon(UiIcon i, int size) Mat
  +fontPath() string
}
class ScreenFlow {
  -UiScreen current_
  +chooseMain(MainOption o)
  +profileChosen()
  +calibrationFinished()
  +back()
}
class SoundManager
class MenuCursor
class GestureRepeat
class TextField
class ProfilePicker
class RoomsModel
class RecordBanner

GameUi *-- UiKit
GameUi *-- SoundManager
GameUi *-- ScreenFlow
GameUi *-- MenuCursor
GameUi *-- GestureRepeat
GameUi *-- ProfilePicker
GameUi *-- RoomsModel
GameUi *-- "3" TextField
GameUi *-- CalibrationTracker
GameUi *-- RecordBanner
GameUi --> GameplaySource
GameUi --> NetSession
GameUi --> PoseSource
UiKit *-- Canvas
UiKit *-- UiAssets
UiKit *-- TextPainter
TextPainter ..> Canvas

class Renderer {
  +render(Camera3D c, BirdAnimation a, float t)
  +setPreview(Mat bgr)
  +setOverlay(Mat bgra)
  +setBirdInstances(vector~BirdInstance~ b)
  +capture(Camera3D c, BirdAnimation a, float t) Mat
}
class Shader {
  +use()
  +set(string name, value)
}
class Mesh
class MeshBuilder {
  +vertices() vector~Vertex~
}
class BirdViewModel
class BirdMotion
class WhaleView
class Window {
  +toggleFullscreen()
}
class Camera3D {
  +vec3 position
  +view() mat4
  +viewProjection() mat4
}
Renderer *-- "7" Shader
Renderer *-- "many" Mesh
Renderer *-- BirdViewModel
Renderer *-- BirdMotion
Renderer *-- WhaleView : unique_ptr
Renderer ..> Camera3D
Mesh ..> MeshBuilder
```

## Nomes repetidos

Há duas estruturas chamadas `Pose`: `::Pose`, o esqueleto da visão (`src/vision/Pose.h`), e `whale::Pose`, a posição da
baleia (`src/events/BoundaryWhale.h`). O `namespace whale` evita o conflito.
