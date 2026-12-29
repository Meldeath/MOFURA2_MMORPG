# 빌드와 검증

## 프로젝트 구성

- [Mofura2](https://github.com/Meldeath/Mofura2) 커밋 `76558323ccbf2d5807c47c2ca8e74a52c26f458e`를 `Engine/` 서브모듈로 사용합니다. 소스 빌드에는 비공개 저장소 읽기 권한이 필요합니다.
- `Build.cmd`는 엔진의 CMake 프로젝트에 `Tools/Project.cmake`로 게임 타깃을 추가합니다. 엔진의 기존 게임 프로젝트를 수정하지 않습니다.
- 독립 C++ 실행 파일에 MofuraRuntime, MofuraRenderer, MofuraRHI, MofuraImGui를 연결했습니다. 엔진의 D3D12RHI, 스왑 체인, CameraView, WAV 로더와 XAudio2 재생기를 사용합니다. 게임 전용 인스턴싱, 그림자와 후처리는 `Source/Renderer.h`와 `Content/Valley.hlsl`에 있습니다.
- 월드와 충돌은 `Valley.h`, A* 길 찾기와 경로 단순화는 `Navigation.h`, 캐릭터 동작과 카메라는 `Actors.h`, 주민 동선은 `Town.h`, 풍등과 불꽃은 `Festival.h`, 의뢰와 전투는 `Adventure.h`, HUD와 메뉴는 `Interface.h`에서 관리합니다. 에디터용 레벨이나 .mofuraproject 형식을 사용하지 않습니다.

## 동료와 NPC의 골격 애니메이션

- `python Tools/Cast.py "G:\FModel\Export_WutheringWaves\Exports\Client\Content"`로 다시 변환합니다. Vista의 변환 환경을 사용합니다. 원본은 `Aki/Character/Role`과 `Aki/Character/NPC`에서 읽으며, 배포 시에는 `Content/Cast.rig`와 `Content/Cast.bc3`만 사용합니다. 모델 번호와 뼈 개수, 사용한 재질과 동작은 `Content/Cast.json`에서 확인할 수 있습니다.
- 모델 0~2는 루엔(Jiyan), 이솔(BaiLian), 하진(Sanhua)입니다. 3~24는 NPC입니다. 모델 순서를 바꾸면 `Source/Town.h`의 의뢰별 배정, `Source/Actors.h`의 여관 손님 배정과 대화 카메라 높이도 함께 확인하세요. 신규 모델 추가 시 `Source/CastGPU.inl`의 모델 수와 텍스처 수를 맞춥니다.
- 정점당 가장 큰 가중치 네 개를 정규화하고, 얼굴 표정 네 개의 변위를 저장합니다. 눈 감기와 한국어 대사의 A·I·O 입 모양은 정점 셰이더에서 혼합합니다. 대기와 이동은 체형별 기본 동작을 사용하며 공격은 원본 동작 일부를 기존 타격 시간에 맞춥니다. 게임이 직접 이동을 계산하므로 애니메이션의 루트 이동은 제외합니다. 탑승과 활 조준에는 관절 방향을 보정하고 기존 게임의 무기를 손에 부착합니다. 원본 재질은 게임의 셀 셰이딩과 1024픽셀 BC3 텍스처 101장으로 근사합니다.
- `--yang-check`의 84~93번은 의뢰인과 동료 대화, 94~97번은 파티의 대기·달리기·공격·탑승, 98~103번은 주민 전체, 104번은 야간 파티, 105~106번은 폭포 인장 근처의 실제 몬스터 전투입니다.

## 동쪽 초소와 별안개 폭포의 인장

- `python Tools/Reed.py "G:\FModel\Export_WutheringWaves\Exports\Client\Content"`로 `Content/Reed.mesh`와 `Content/Reed.bc3`를 생성합니다. 변환 환경에는 `numpy`, `zstandard`, DXT5 저장을 지원하는 `Pillow`가 필요합니다. 이 도구는 `TianCheng`과 `ZhuiYueJie`에서 모델 12종을 읽고 8장의 텍스처를 9단계로 축소해 저장합니다. 런타임에는 원본 경로가 필요 없습니다.
- 건물의 표면은 Vista에 있는 재질에 대응시키고, 목재와 금속 등 복합 재질은 게임 셰이더로 근사합니다. 등롱과 천막에 쓰는 번호는 200~207이며 Grove 텍스처 배열의 24~31번에 들어갑니다. 알파는 발광 마스크이므로 RGB와 별도로 축소합니다.
- 지면 높이와 배치 제한은 `Source/Reed.h`, 건물과 인장 연출은 `Source/ReedLand.inl`에 있습니다. 길을 움직일 때는 `Content/Valley.hlsl`의 포장 범위와 `Source/Interface.h`의 지도 경로도 함께 확인하세요. 관문의 별 문양은 양면 메시로 생성하며, 관문 지붕과 함께 4cm 간격으로 높이를 계산해 활공과 카메라 충돌에 사용합니다.
- `EastWatch.cmd`는 `--east-watch`로 별도 여정을 엽니다. `Saved/EastWatch.json`이 없으면 다리에서 시작하고, 있으면 같은 파일을 불러옵니다. 기존 파일이 손상되면 덮어쓰지 않고 오류를 표시합니다. 숨김 창을 사용하는 게임 자동 검사는 가상 데스크톱 해상도와 관계없이 입력 좌표와 렌더링 크기를 1600×900으로 맞춥니다.
- 여정 단계 7에서 초소 대화가 가능합니다. 8에서는 청록색 결정과 고리가 나타나고, 9부터는 금빛이 남습니다. `--yang-check`는 66~83번 장면에서 관문, 폭포 인장과 지도, 야간 조명을 확인합니다. 탈것과 동료의 이동, 전투 지점 여덟 곳으로의 길 찾기, 관문과 정자 착지(30·60·144Hz), 의뢰 전환과 `Saved/Validation/reed-route.json` 재로드를 검사합니다.

## 달물 강의 물안개정

```powershell
python Tools/Quay.py "G:\FModel\Export_WutheringWaves\Exports\Client\Content"
```

- Vista 도구와 같은 환경에서 실행합니다. `Tools/Quay.py`는 기단, 계단, 난간 기둥, 난간판, 누각 5개 모델을 `Content/Quay.mesh`로 변환합니다. 표면은 기존 `Vista.bc1`을 함께 사용합니다. 누각은 기둥 두께를 유지하면서 각 모서리의 시야를 넓혔습니다.
- `Source/Quay.h`는 마을 동쪽 골목의 지형을 평탄하게 만들고 강변을 깎습니다. `field()`는 물 아래 지면, `floorY()`는 계단과 정자 바닥을 포함한 보행 높이입니다. `Source/QuayLand.inl`은 기둥과 난간의 충돌 영역을 설정하고 입구, 강변 조경, 야간 조명을 배치합니다. 정자 중심은 X 16.5m, Z 46m입니다.
- `--yang-check`의 50~65번 화면에서 진입로와 실내, 야간, 지도, 지붕에서 본 폭포와 다리, 강에서 본 정자를 확인할 수 있습니다. 마을, 다리 양쪽, 폭포 인장과의 왕복 경로, 난간과 기둥, 카메라의 처마 통과 여부, 배의 서쪽 항로 경계도 검사합니다.
- `quay::Roof`는 로딩 시 누각 지붕의 삼각형을 4cm 간격으로 샘플링해 처마 안쪽과 기와 바깥쪽의 높이를 구분합니다. `--yang-check`에서 초당 30, 60, 144프레임으로 활공 착지, 처마에서 내려오기, 실내 점프를 시뮬레이션합니다.

## 성문과 장터, 두 대륙의 식생

```powershell
python Tools/Grove.py "G:\FModel\Export_WutheringWaves\Exports\Client\Content"
```

- 위 명령은 원본 모델과 텍스처에서 `Content/Grove.mesh`와 `Content/Grove.bc3`을 다시 만듭니다. 이미 변환한 파일로 실행할 때는 원본 폴더가 필요 없습니다. 변환할 때는 아래의 Vista 도구와 같은 환경이 필요합니다. BC3 인코딩은 Pillow 12.3.0으로 확인했습니다.
- `Source/GroveLand.inl`은 성문 석상과 충돌 영역, 장터 등롱, 나무와 꽃잎을 배치합니다. 상점별 진열은 `VistaLand.inl`에서 조정합니다. 대륙의 나무는 `HighlandWorld.inl`에서 지역과 거리에 따라 선택하며 먼 나무에는 기존 단순 모델을 사용합니다.
- 정점의 재질 번호 176~199가 1024×1024 BC3 텍스처 배열의 24개 레이어를 가리킵니다. 잎은 작은 밉에서도 면적이 유지되도록 투명도를 보정합니다. 본 화면, 수면 반사, 햇빛 그림자와 비 가림에 같은 잎 모양을 사용합니다.

## 왕성 건축과 산지

사용자가 지정한 로컬 장면 자료에서 건축물·소품 14종과 암석 7종을 골랐습니다. Python에서 NumPy, zstandard, DXT1 인코딩을 지원하는 Pillow가 필요합니다. 이 빌드에서는 Pillow 12.3.0을 사용했습니다. 프로젝트 루트에서 아래 명령으로 재생성합니다.

```powershell
python Tools/Vista.py "G:\FModel\Export_WutheringWaves\Exports\Client\Content"
```

- `Tools/Vista.py`는 Aki/Scene 아래 천성 건축물, 공통 암석과 지형 재질을 사용합니다. UEFormat의 첫 번째 사용 가능 LOD에서 센티미터를 미터로 변환합니다. 28바이트 정점 크기를 유지하면서 RGB에 로컬 법선을, 기존 법선 자리에 UV와 높이별 명암을 기록합니다. 재질 번호 128부터 175까지가 `Content/Vista.bc1`의 48개 레이어를 가리킵니다. 원본 복합 재질의 유리와 콘크리트에는 간소화한 대체 재질을 사용합니다.
- `Source/VistaGPU.inl`은 BC1 밉맵을 D3D12 배열로 올립니다. t4와 s2를 사용하며 물에 비친 건물에도 같은 텍스처를 적용합니다. 모델은 `Content/Vista.mesh`에 79,383개 삼각형으로 저장됩니다. 게임 실행에 원본 내보내기 폴더는 필요하지 않습니다.
- `Source/VistaLand.inl`은 기존 건물의 지도 표시, 이동 경로, 상호작용 위치를 유지하면서 외관을 교체합니다. 강을 건너는 아치교 윗면은 변환 시 30m 구간의 `floorY` 곡선에 맞춥니다. 일부 상점은 기존 장터 메시에서 과일과 바구니만 추출해 새 판매대 위에 올립니다.
- `Content/Vista.ridge`에는 절벽 5종을 위에서 내려다본 65×65 높이 격자가 들어 있습니다. `Source/VistaRidges.inl`은 대륙을 불러올 때 각 격자를 기존 지형 위에 한 번씩 적용합니다. 수면과 도로를 보존하며 경사, 충돌, 지도와 활공 착지에 같은 높이를 사용합니다. 지형 변경 후에는 `--highlands-check`의 대륙별 능선 수와 높이 차이를 확인하세요.
- `--yang-check`는 28~49번 화면에서 낮과 밤의 왕성, 폭포, 아치교, 여관, 성문 석상과 시장 진열을 기록합니다. 석상 받침대와 성문 양쪽 벽의 충돌 및 중앙 통로의 통과 여부도 검사합니다. `--test`는 동료와 탈것의 강 횡단 및 실내 진입, 카메라 충돌을 검사합니다. 로컬 패키지는 사용자 제공 리소스를 포함하므로 외부 배포 전에는 해당 자산의 사용 범위를 확인하세요.

## 운해 대륙 건축물

- `Tools/Gales.py`는 Blender에서 `Tools/MarineKit.py`를 사용해 19개 메시를 만듭니다. `blender --background --factory-startup --python-exit-code 1 --python Tools/Gales.py`로 `Content/Gales.blend`와 `Content/Gales.mesh`를 다시 생성할 수 있습니다. 실행에 필요한 파일은 `.mesh`입니다.
- `Source/GalesLand.inl`은 연무 왕도 남문과 하늘탑 광장 배치, 길의 높이와 기둥·보 충돌을 담당합니다. `Source/HighlandWorld.inl`은 거리별 누각 모델과 창살, 꽃잎, 조명을 그립니다. 재질 104~107은 꽃송이, 꽃잎, 창호와 기와에 사용합니다.
- `--capital`은 같은 대륙 기록을 읽어 연무 왕도 남문에서 시작합니다. `--highlands-check`는 별도 기록으로 세 가지 프레임 속도에서 걷기, 승마, 거점 활성화와 빠른 이동을 검증합니다. `Saved/Validation/highlands-208.ppm`은 시작 화면이고 209~232는 남문, 광장, 건물 전면과 공중 시점입니다.

## 두 대륙의 조명

`Source/SkyClock.inl`에서 낮, 노을, 밤, 새벽 사이의 보간과 억새 메시를 생성합니다. 대륙 전용 셰이더 경로에서만 `Scene.cloud`를 이 순서의 가중치로 사용합니다. `HighlandWorld.inl`의 직사광 방향은 풍경, 양양 모델과 그림자 카메라에 공통으로 적용합니다. `Content/Valley.hlsl` 변경 후에는 일반 빌드 과정에서 셰이더를 다시 굽습니다.

`Starfall.exe --highlands-check`가 키보드 입력, 자동 순환, 메뉴 진입 중 시간 정지를 검증합니다. `Saved/Validation/highlands-186.ppm`부터 같은 시점의 조명을 4장씩 확인할 수 있습니다. 186~189는 남풍 언덕, 190~193은 풀밭, 194~197은 수면, 198~201은 적월 해안입니다. 202~203은 밤의 제단과 함선, 204~207은 활공입니다.

## 양양 플레이어 모델

- 이 로컬 빌드의 `Content/Yangyang`은 사용자가 지정한 WutheringWaves 콘텐츠 폴더의 캐릭터와 검, 텍스처 및 동작을 사용합니다. 원본 폴더에 쓰지 않습니다. 외부 배포 시에는 원본 자산에 대한 이용 권한을 확인하세요.
- 게임 실행에는 변환된 리그와 PNG, HLSL만 필요합니다. 원본 폴더나 Blender 없이 구동됩니다. 리그를 다시 만들 때는 NumPy가 있는 Python 3.10 이상에서 `python Tools/Zephyr.py "G:\Mofura2_WutheringWaves\Content\WutheringWaves"`를 실행합니다.
- 변환기는 GLB 조인트를 이름으로 Mofura 본 순서에 맞추고 역바인드 행렬, 가중치, 15개 클립을 저장합니다. `Source/ZephyrRig.h`에서 보간과 안장 자세를 계산하고 `Source/ZephyrGPU.inl`과 `Content/Yangyang/Player.hlsl`에서 표면, 윤곽선, 그림자를 그립니다. 이동과 충돌은 기존 게임이 담당합니다. 별도의 외형 설정은 저장하지 않습니다.
- `Starfall.exe --yang-check`는 저장 기록과 분리해 전신, 확대, 선택 화면, 이동, 승마, 활공, 직업별 공격, 회피, 보스와 조작 전환을 확인합니다. 결과는 `Saved/Validation/Yangyang.log`와 `yangyang-0.ppm`부터 `yangyang-43.ppm`까지 기록합니다.

## 빌드

Visual Studio 2026의 C++ 데스크톱 개발 도구와 Windows SDK, CMake 4.2 이상, Git이 필요합니다. 첫 구성 시 엔진 의존성을 다운로드합니다.

```powershell
git submodule update --init Engine
.\Build.cmd
.\Starfall.exe
```

다시 빌드할 때는 `cmake --build Engine/build --config Release --target Starfall --parallel 10`을 사용할 수 있습니다.

## 리소스 재생성

`Content/Atelier.blend`의 230개 오브젝트와 게임용 `Lumen.mesh`는 `Tools/Forge.py`에서 함께 생성합니다. 실내 모델과 별고래는 이 스크립트에서 호출하는 `Tools/Interiors.py`에, 혈통별 얼굴과 머리, 표정과 손 인사용 모델은 `Tools/Portraits.py`에 정의되어 있습니다. `Tools/Landscape.py`가 돌다리와 성문 등 9종을 만들고 `Tools/Streets.py`가 건축 장식, 강변 식생, 낙엽 등 18종을 덧붙입니다. `Tools/MoonGarden.py`는 정원 모델 12종을, `Tools/Solstice.py`는 겨울 장식 7종을 추가합니다. `Tools/Harbor.py`는 기낭, 선실, 프로펠러, 시계탑, 정박장, 유도등, 기중기와 화물 8종을 추가합니다. `Tools/Skiff.py`는 달물 나루의 선체, 물레바퀴와 연꽃등 3종을 만듭니다. `Tools/Grotto.py`는 동굴, 수정과 버섯, 수문과 문양, 천구의를 구성하는 모델 13종을 추가합니다. `Tools/Orrery.py`는 천구의 원판과 고리, 문양을 놓을 자리, 꽃잎과 꽃받침, 별과 연결선 등 9종을 제작합니다. `Tools/Dawn.py`는 등대, 궁전의 돔과 첨탑, 아치, 섬, 나무 두 종류, 폭포와 암초, 깃발과 태양 문장 등 11종을 제작합니다. `Tools/Palace.py`는 궁전 입구, 문짝, 난간, 기둥, 유리창, 천장, 등불, 원형 창틀, 덧창, 받침대와 바다 등 11종을 만듭니다. `Tools/Canopy.py`는 천년목, 꽃송이, 꽃잎, 바람 고리, 깃털, 바닥 문양, 잔디밭, 들꽃, 풍등 9종을 추가합니다. `Tools/Atlas.py`는 별빛 항로의 눈금 테두리, 장식 고리, 나침반, 날개, 받침대, 궤도와 달 7종을 만듭니다. 블렌더 솔리드 뷰에서 색상 속성 Dye를 볼 수 있습니다. 스크립트를 다시 실행하면 두 파일이 교체되므로 수동 편집본은 별도로 보관하세요. `Tools/Score.py`로 기존 음원 27개를, `Tools/Ambience.py`로 풀밭의 바람, 폭포, 종소리, 빗소리와 천둥을 만듭니다. `Tools/GroveSound.py`의 정원 음악과 효과음 4개, `Tools/WinterScore.py`의 겨울 연주곡과 효과음 4개, `Tools/Starwind.py`의 비행선 음악과 효과음을 담은 1개 파일을 합쳐 41개 WAV를 사용합니다. 물레바퀴가 물을 치는 효과음은 `Tools/Paddle.py`로 만듭니다. 수문이 열리는 소리와 메아리는 `Tools/Sluice.py`로 만듭니다. `Tools/Dial.py`는 걸쇠가 맞물리는 소리와 펼쳐지는 꽃잎의 바람 소리를 만듭니다. 달빛만과 노을 해협, 별비늘 낚시, 별등대 군도, 일식의 성소와 서리 종루 전용 효과음을 포함한 전체 WAV 파일 수는 57개입니다. Python과 NumPy가 필요합니다. 프로젝트 루트에서 실행합니다.

```powershell
blender -b --factory-startup --python-exit-code 1 --python Tools/Forge.py
python Tools/Score.py
python Tools/Ambience.py
python Tools/GroveSound.py
python Tools/WinterScore.py
python Tools/Starwind.py
```

## 적월 해상 거점

- `Flotilla.cmd`는 `Starfall.exe --flotilla`로 내해 출항지에 진입합니다. 항로와 전투 상태는 `Source/Flotilla.inl`, 배의 조작과 공격 판정은 `Source/FlotillaPlay.inl`에 있습니다. `Saved/Highlands.json`의 선택 필드 `escort`는 최단 시간(밀리초)과 최고 잔여 내구도입니다. 기존 기록에 없으면 둘 다 0으로 처리합니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Flotilla.py`로 호위함, 보급선, 적선, 기함, 부표의 원본과 메시를 다시 생성합니다. 배 위에서는 `Valley.hlsl`의 수면 셰이더에 두 선박의 위치, 방향, 속도를 전달합니다.
- `Vanguard.cmd`는 `Starfall.exe --vanguard`를 실행합니다. `Saved/Highlands.json`의 `vanguard`에 잔화 포대, 해류 수문, 황혼 용광로의 최단 시간을 밀리초로 보관합니다. 미점령은 0입니다. 직접 실행 시 첫 미점령 거점으로 이동하고 세 곳을 전부 완료하면 잔화 포대부터 다시 시작합니다.
- `Source/RedmoonLand.inl`에서 동쪽 지형을 읽고 내해에 세 섬을 만듭니다. 좌표와 갑판 높이는 `Source/Vanguard.inl`의 `forts`를 공유합니다. 이동, 상호작용과 갑판 경계는 `VanguardPlay.inl`, 월드 표시와 안내는 `VanguardWorld.inl`, `VanguardHud.inl`에서 처리합니다. 기존 지역 발견 수 180개에는 별도 작전 기록을 합산하지 않습니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Vanguard.py`로 `Content/Vanguard.mesh`와 `Content/Vanguard.blend`를 만듭니다. `python Tools/VanguardSound.py`는 포탄 낙하와 반사 효과음 `siegeDive.wav`, `siegeWard.wav`를 32kHz 스테레오로 생성합니다.
- `Source/VanguardCheck.inl`은 `--highlands-check`에서 세 섬의 높이, 주변 해역, 구조물 충돌, 파괴된 포탑 통과, 제한 시간, 실패 처리, 저장 호환성, 보스전 지원 효과를 검증합니다. 세 직업이 서로 다른 순서로 모든 거점을 공략하며 30·60·144Hz에서 반복합니다. 도전은 각 입구에서 시작하며 이동, 공격과 반사 입력을 시뮬레이션합니다.

## 적월 제단 필드 보스

- `Ember.cmd` 또는 `Starfall.exe --ember`는 두 대륙 탐험 기록을 불러와 적월 제단으로 이동합니다. 별도 인스턴스로 전환하지 않고 `Source/RedmoonLand.inl`에서 내해 섬의 일부를 정리해 제단 바닥과 이동 높이를 맞춥니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Ember.py`로 제단, 기둥, 동력핵, 회전 고리, 봉인 결정 5개 메쉬를 생성합니다. `python Tools/EmberSound.py`는 `Tools/ConvoySound.py`의 합성 함수를 이용해 공격 예고와 봉인 파괴 효과음을 스테레오 PCM으로 출력합니다.
- `Source/Ember.inl`에서 판정 거리와 기술 상태를 정의합니다. `EmberWorld.inl`과 `EmberHud.inl`에서 위험 범위, 남은 시간, 결정 방향을 표시하고 `EmberPlay.inl`에서 피해와 보상을 처리합니다. 버전 2 탐험 파일에 난이도별 최단 시간(밀리초)을 저장하는 선택 필드 `heart`를 추가했습니다. 미완료 값은 0입니다.
- `Source/EmberCheck.inl`은 `--highlands-check`의 일부입니다. 세 직업과 두 난이도별로 30·60·144Hz에서 입구부터 이동, 회피, 해제, 회복, 토벌을 시뮬레이션합니다. 시간 초과, 실패, 이탈, 저장 호환성과 보상의 대기시간 변화도 확인합니다.

## 운해·적월 대륙

- `Redmoon.cmd`는 `Starfall.exe --redmoon`을 실행합니다. 기존 위치가 서쪽일 때 동쪽 노을 관문으로 이동하며 동쪽에서는 마지막 지점을 복원합니다. 두 대륙은 하나의 탐험 기록을 공유합니다. 처음 저장할 때 버전 1의 90자리 발견 기록을 보존하고 동쪽 90자리를 덧붙여 버전 2로 갱신합니다.
- `python Tools/HighlandsMap.py --redmoon`은 `Tools/RedmoonMap.py`의 지형을 사용해 `Content/Redmoon.land`를 굽습니다. `Source/RedmoonLand.inl`에서 동쪽 구획의 x에 8,192m를 더하고 바다 한 열을 공유하는 4,097 × 2,049 격자로 두 지도를 연결합니다. 가로 16.384km, 세로 8.192km이며 해협 양쪽의 모든 육지 표본은 동서로 1,268m 이상 떨어집니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Redmoon.py`에서 `Content/Redmoon.blend`와 `Content/Redmoon.mesh`를 만듭니다. 새 모델은 월식 궁성의 중앙 궁전, 돔 건물 2종, 초승달 탑, 비행 고리, 사암 기둥, 현무암 기둥, 야자수, 선인장, 산호나무입니다.
- `Source/RedmoonTravel.inl`에서 해협 고리 통과와 가속, 항로 이탈, 도착 시 자동 전진 정지, 양쪽 거점 이동을 처리합니다. 고리는 해발 366m에서 215m 간격으로 배치합니다. 지도에서 R은 세계 지도, Tab은 다른 대륙 미리보기, G는 비행, J는 반대편 거점으로 이동입니다.

- `Highlands.cmd`는 `Starfall.exe --highlands`를 실행합니다. 게임에서는 시작 화면이나 본편 야외에서 영문 O로 입장합니다. `Source/HighlandInput.inl`과 `HighlandHud.inl`이 입력 및 월드맵을 담당합니다.
- `python Tools/HighlandsMap.py`로 높이, 권역, 길과 탐험 지점 90곳을 `Content/Highlands.land`에 생성합니다. 4m 간격의 2,049 × 2,049 꼭짓점과 1/16m 단위 높이를 사용합니다. 8,192m × 8,192m를 탐험할 수 있고 바깥쪽 수면은 수평선 표현용입니다. 육지 면적은 4m 격자마다 한 점의 높이가 양수인 칸을 합산한 근삿값입니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Highlands.py`는 `Content/Highlands.blend`와 `Content/Highlands.mesh`를 출력합니다. 나무와 침엽수, 바위, 절벽, 하늘탑, 첨탑, 아치, 유적, 공중 고리, 상자 10종을 만듭니다. 주택과 풍차는 기존 `Lumen.mesh`의 모델입니다.
- `Source/Highlands.h`에서 원본 높이 배열을 처음 입장할 때 읽고, 16 × 16칸 단위로 지면을 세분화합니다. 플레이어가 48m 구획 경계를 넘으면 메쉬를 다시 만들며, 이웃 구획의 세밀한 변에 꼭짓점을 추가해 균열을 막습니다. `Source/Renderer.h`의 프레임별 버퍼에는 변경된 지형만 업로드합니다. `Source/HighlandWorld.inl`은 지형을 따라 시점과 그림자 범위를 조절합니다. 조명, 대기, 바다의 색은 `Content/Valley.hlsl`에서 처리합니다.
- `Source/HighlandPlay.inl`에서 입장 직전의 `JourneyState`를 보관하고 이동, 비행, 상호작용과 수호자 전투를 진행합니다. 탐험 지점 비트, 마지막 귀환 거점, 평면 위치, 시선과 목적지는 `Saved/Highlands.json`에 보관합니다. 손상됐거나 다른 프로세스에서 변경한 기록은 덮어쓰지 않습니다.
- `Source/FlotillaCheck.inl`은 30·60·144Hz 항로 완주, 인양 여부에 따른 방어력, 4개 봉쇄선과 기함, 방어 실패와 재도전, 암초 충돌, 자동 추종, 하선, 거점 보상, 저장 호환성을 점검합니다. 화면 136~177은 지도에서의 승선부터 실제 항해와 전투를 진행해 캡처합니다.
- `Starfall.exe --highlands-check`는 육지 면적과 최고점, 30·60·144Hz 장거리 이동, 착지와 수면 이동, 180곳의 발견, 해협 양방향 비행 및 수면 횡단, 구버전 기록 변환, 보상, 부활, 기록 복원 및 잘못된 저장 보호를 검사합니다. 숨긴 창에 키보드와 지도 클릭 입력을 보내 입장, 비행, 지도 확대와 선택, 일시 정지, 복귀도 확인합니다. 결과는 `Saved/Validation/Highlands.log`와 `highlands-*.ppm` 178장에 남습니다. 지점별 검사는 각 장소에서 시작하고 장거리 이동 검사는 남풍 언덕부터 북쪽 경계까지 연속 비행합니다.

## 서리 종루

- `Belfry.cmd`는 `Starfall.exe --belfry`를 실행합니다. F11로 연 파티 던전 준비 화면에서 V를 누르면 두 던전 사이를 전환합니다. 두 던전은 `JourneyState` 복원과 입장 절차를 공유합니다. 서리 종루의 기록과 본편 효과는 `Saved/Belfry.json`에 있는 일반·영웅 승리 횟수와 최고 기록에서 불러옵니다.
- `Source/Belfry.h`의 위협도 인덱스는 플레이어, 루엔, 이솔, 하진 순입니다. `Source/BelfryFight.inl`에서 도발, 방어, 이솔의 치유, 사망 시 구출 시간, 쌍날 및 눈보라 판정을 처리합니다. `Adventure.h`에서 실제로 준 피해를 위협도에 반영합니다. `BelfryWorld.inl`의 바닥 경고와 `Sanctum.h`의 피격 판정이 같은 반지름과 각도를 사용합니다. `BelfryHud.inl`은 공격 표적과 대응 시간을 표시합니다.
- 프로젝트 루트에서 `blender -b --factory-startup --python-exit-code 1 --python Tools/Belfry.py`를 실행하면 `Content/Belfry.blend`와 `Content/Belfry.mesh`를 생성합니다. 바닥, 종을 매단 아치, 빙산, 받침대, 회전 고리, 동력핵, 얼음 감옥 등 모델 7종을 포함합니다. `python Tools/BelfrySound.py`는 NumPy로 눈보라와 반사 효과음 `frostGale.wav`, `frostParry.wav`를 합성합니다.
- `Starfall.exe --belfry-check`는 세 직업의 일반·영웅 전투를 각각 30·60·144Hz에서 실행합니다. 위협도, 조기 방어, 치유사 부활 및 패배, 피해 경계, 방어막, 기록 저장과 본편 효과를 검사하고 `Saved/Validation/Belfry.log`와 `belfry-*.ppm`을 생성합니다. `--test`에서는 F11과 V로 던전을 바꾸고 E와 F로 이솔을 보호한 뒤 일시 정지, 클리어, 영웅 재도전 및 필드 복귀까지 확인합니다. 검사 기록은 개발용 폴더에만 저장합니다.

## 일식의 성소

- `Sanctum.cmd`는 `Starfall.exe --sanctum`을 실행합니다. 일반 실행 중에는 F11로 진입합니다. `Source/Adventure.h`가 `JourneyState`를 보관한 뒤 기존 직업별 공격 및 AI 동료 전투와 `SanctumFight.inl`의 결계, 시전, 피해 분담 판정을 함께 실행합니다.
- `Source/Sanctum.h`의 `Archive`가 난이도별 기록을 `Saved/Sanctum.json`에 별도로 보관합니다. 파일 손상이나 외부 변경을 감지하면 쓰기를 중단합니다. 재입장 시 전투는 처음부터 시작합니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Sanctum.py`로 `Content/Sanctum.blend`와 `Content/Sanctum.mesh`를 생성합니다. `python Tools/SanctumSound.py`로 시전 경고와 결계 파괴 효과음을 만듭니다.
- `Starfall.exe --sanctum-check`는 세 직업과 두 난이도의 전투를 30·60·144Hz로 진행합니다. 패배와 광폭화, 결계 시간 초과, 기록 보호 및 복귀 상태도 확인합니다. `Saved/Validation/Sanctum.log`와 `sanctum-*.ppm`에 결과가 남습니다. `--test`는 F11부터 E 차단, 영웅 재도전, X 복귀까지 키 입력을 검증합니다.

## 별등대 군도

- `Harbor.cmd`는 `Starfall.exe --beacon-isles`를 실행합니다. `Source/Harbor.h`의 120Hz 시뮬레이션이 배의 관성과 충돌, 소용돌이, 관문 통과와 기록을 처리합니다. `HarborWorld.inl`과 `Content/Valley.hlsl`이 섬과 등대, 물의 항적과 소용돌이를 그립니다. `HarborInput.inl`과 `HarborHud.inl`에서 활동 전환과 지도를 처리합니다.
- `Source/HarborLog.h`의 운반 중인 등불 번호와 코스별 기록은 `Storm.json` 버전 1의 선택 항목 `harbor`에 들어갑니다. 최초 운반 기록이 있는 섬 수로 등대 층수를 계산합니다. 기존 기록의 낚시 도감, 보유 장비, 일반 호위 및 토벌 결과를 이용해 운반 자격을 결정합니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/BeaconIsles.py`로 `Content/Harbor.blend`와 `Content/Harbor.mesh`를 생성합니다. 기존 `Tools/Harbor.py`는 별바람 비행항에 사용됩니다. `python Tools/HarborSound.py`는 물살과 관문 소리를 합성합니다.
- `Starfall.exe --beacon-check`는 30·60·144Hz에서 가속과 방어막 사용을 달리해 5코스를 45회 주행합니다. 구버전 기록, 잘못된 저장 파일, 보상, 재시작도 확인합니다. 결과는 `Saved/Validation/BeaconIsles.log`와 `harbor-*.ppm`에 있습니다. `--test`는 실제 게임의 입력 처리 경로로 각 섬에 진입하고 필드 복귀까지 확인합니다.

## 별비늘 낚시

- `Angling.cmd`는 `Starfall.exe --angling`을 실행합니다. `Source/Angling.h`에서 120Hz 간격으로 투척 거리, 찌의 상태, 챔질, 물고기의 방향과 도약, 줄의 장력, 보상과 기록을 계산합니다. `AnglingWorld.inl`과 `Content/Valley.hlsl`에서 물고기와 수면을 그립니다. `AnglingHud.inl`은 무리 선택, 거리와 장력, 도감과 상점을 그립니다.
- `Source/FishBook.h`는 크기를 mm 단위로 보관합니다. `StormRecord.h`에서 기존 파일의 선택 필드 `angling`을 읽습니다. 포획과 구매 직후 파일을 저장합니다. 다른 방식으로 저장 파일을 수정하면 기존 해상 기록 보호 절차에 따라 덮어쓰기를 중단합니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Angling.py`로 어종 9개와 부두, 찌, 연꽃, 수정 군락을 생성합니다. `Content/Angling.blend`와 `Content/Angling.mesh`가 교체됩니다. `python Tools/AnglingSound.py`는 함포 효과음 생성기에 쓰인 스테레오 출력 함수를 이용해 물보라와 릴 소리를 별도로 합성합니다.
- `Starfall.exe --angling-check`는 장비 없이 9종을 각각 30, 60, 144Hz로 잡고, 줄을 감는 입력을 150ms마다 갱신하는 검사도 수행합니다. 실패 6종, 도감 이동, 중복 구매 차단, 최고 기록, 해상전 보상과 잘못된 저장 파일 보호를 확인합니다. 결과는 `Saved/Validation/Angling.log`와 `angling-*.ppm`에서 확인하세요. `--test`는 키보드와 마우스로 낚시터에 진입해 찌를 던지고 챈 뒤 도감을 열고 필드로 복귀하는 입력도 확인합니다.

## 노을 해협 호위전

- `Convoy.cmd`는 `Starfall.exe --convoy`를 실행합니다. 폭풍의 심장에서 C로 들어가거나 F1으로 돌아올 수 있습니다. `Source/Convoy.h`에서 120Hz 간격으로 수송선 기준 이동, 충돌, 사격, 보급, 반사와 구간 전환을 처리합니다. 포탄은 발사 선박의 번호를 보관해 다른 배가 파괴되어도 올바른 목표로 되돌아갑니다. 반사 시간은 42틱입니다.
- `ConvoyWorld.inl`과 `Content/Valley.hlsl`에서 해협, 선박, 조준 경고선, 포격과 보호막을 그립니다. `ConvoyHud.inl`은 장비, 정비 선택, 내구도와 점수를 표시합니다. 승리 후 `StormRecord.h`의 선택 필드 `convoy`에 난이도별 최고 점수와 승리 수, 수송선 무피격 여부를 저장합니다. 첫 일반 승리는 인양 내구도, 첫 심연 승리는 토벌 충전량을 높입니다.
- `blender -b --factory-startup --python-exit-code 1 --python Tools/Convoy.py`로 수송선, 돌격선, 포격선, 기함, 기뢰, 단풍 섬과 등대 모델 7종을 생성합니다. `Content/Convoy.blend`와 `Content/Convoy.mesh`가 교체됩니다. `Tools/MarineKit.py`의 형상 제작과 내보내기 함수를 인양과 호위전에서 공유합니다. `python Tools/ConvoySound.py`로 함포와 보호막 효과음 2종을 생성합니다.
- `Starfall.exe --convoy-check`는 두 난이도와 기본 배 및 장비 3종을 각각 30, 60, 144Hz로 진행합니다. `Source/ConvoyCheck.h`에서 입력을 보내며 시뮬레이션과 저장 호환성을 검증합니다. 로그는 `Saved/Validation/Convoy.log`, 화면은 `convoy-*.ppm`에 기록합니다. `--test`는 C로 들어가 이동, 보호막, 일시 정지, 재시도와 두 차례 강화를 검사한 뒤 마지막 한 발로 승리 처리와 인양 보상 적용을 확인합니다.

## 달빛만의 보물

- `Moonbay.cmd`는 `Starfall.exe --moonbay`를 실행합니다. `Source/Moonbay.h`는 120Hz로 항해, 소용돌이의 유속, 음파와 견인줄 장력을 계산합니다. `MoonbayWorld.inl`에서 같은 좌표를 수면 셰이더로 보내고 `MoonbayHud.inl`에서 해도와 장비 상태를 그립니다. `StormRecord.h`는 기존 점수와 함께 선택 필드 `moonbay`를 저장합니다. 첫 상자 회수 시점에 장비를 저장하고, 세 번째 회수 시점에 완주 정보도 저장합니다.
- Blender에서 별도 모델 네 개를 만들려면 `blender -b --factory-startup --python-exit-code 1 --python Tools/Moonbay.py`를 사용하세요. `Content/Moonbay.blend`와 `Content/Moonbay.mesh`만 교체합니다. `python Tools/BaySound.py`로 음파와 권양기 효과음 두 개를 다시 합성합니다. 실행에는 `Moonbay.mesh`와 두 WAV 파일이 추가로 필요합니다.
- `Starfall.exe --bay-check`는 두 난이도와 15개 항로를 각각 30, 60, 144Hz로 실행합니다. `Source/MoonbayCheck.h`의 자동 조작은 게임의 이동, 가속, 탐색, 연결, 보호막 입력만 사용합니다. 케이블 파손과 재연결, 제한 시간, 재도전, 부분 보상 저장과 이전 토벌 저장 파일 호환성, 장비 3개도 검사합니다. 로그와 화면은 `Saved/Validation/Moonbay.log`와 `bay-*.ppm`에 남습니다. 전체 `--test`는 T로 입장하여 장비를 얻고 다시 토벌전에 들어가는 조작 경로도 검사합니다.

## 폭풍의 심장

- `StormRaid.cmd`는 `Starfall.exe --storm-raid`로 시작합니다. `Source/StormRaid.h`가 120Hz로 배의 이동, 투사체, 회피 판정과 봉인을 처리합니다. `Source/StormHud.inl`에서 버튼과 상태창을 그리고, `Content/Valley.hlsl`에 같은 좌표와 충돌 반경을 전달해 물 위에 경고를 표시합니다.
- `Source/StormRecord.h`는 개인 여정과 분리한 `Saved/Storm.json`을 관리합니다. 버전이나 기존 파일 수정 시각이 달라지면 덮어쓰기를 중단합니다. `Source/Adventure.h`에서 문장의 생명력과 반격 보너스를 적용하며 연습 모드는 제외합니다.
- `Starfall.exe --storm-check`로 일반과 심연을 30, 60, 144Hz 입력으로 검증합니다. 결과는 `Saved/Validation/Storm.log`와 `storm-*.ppm`에 남습니다. 기록 저장과 손상 방지 검사는 검증 전용 `StormCheck.json`에서 실행합니다. `Starfall.exe --test`는 지도에서 입장한 뒤 마우스 사격, 회피, 일시 정지, 재도전과 복귀도 검사합니다. L로 출항해 등대 세 곳을 점등한 뒤 F1으로 입장할 때의 축복, 전투 후 같은 위치로의 복귀, 항해 종료 후 단독 전투에서의 초기화도 확인합니다.

## 검증 및 영상

- `Starfall.exe --test`는 종료 코드 0으로 성공을 알립니다. 결과는 `Saved/Validation/test.log`, 오류는 `Saved/error.log`에 기록됩니다.
- 테스트는 격자에서 경로를 찾고 캐릭터 조작을 시뮬레이션합니다. 주민 20명의 이동, 3단계 배달과 보상, 이전 저장 파일 호환, 동료 대형과 위험 범위 이탈, 잔치 발사 및 폭발음 각 18회, 세 직업의 16개 의뢰와 저장 복원, 3개 저장 칸과 덮어쓰기 확인, 540개 카메라 방향, 장애물 우회, 회피와 낙성, 기술 적중 시점, 부활과 착륙, 270개 장면, 사진과 초상화 PNG 2개, 입력 처리를 검사합니다. 오디오 장치가 있으면 XAudio2 무음 재생을 확인하고, 없으면 그 항목을 SKIP으로 남깁니다. 테스트용 저장 파일은 `Saved/Validation`에만 씁니다. 창을 숨긴 테스트의 처리 시간은 실제 플레이 프레임 속도를 나타내지 않습니다.
- 전투 테스트는 세 직업의 3연타와 중단, 30·60·120Hz에서의 투사체 적중, 동료의 타격 지연, 돌진, 완벽 회피와 한 번만 적용되는 반격을 검사합니다. F6 연습은 직업별 승리와 패배, 재도전, 마우스 대형 변경, 전투 도움말과 시간 정지, 캐릭터 선택 복귀 및 저장 파일 보존을 확인합니다.
- 실내 이동과 충돌, 장면 배치는 `Source/Halls.h`, 의뢰와 보상 및 실내 진행은 `Source/Adventure.h`에 있습니다. `--test`로 실내 충돌 72개 방향과 카메라 288개 방향, 출발부터 왕성까지 이동, 잘못된 음과 시범 재생, 중복 보상 방지, 과거 저장 버전 및 실내에서 저장한 좌표, 마우스와 숫자 키 연주를 검사합니다.
- 외모와 표정 계산은 `Source/Portrait.h`, 캐릭터 자세와 인물 카메라는 `Source/Actors.h`, 눈동자와 입 모양은 `Content/Valley.hlsl`에서 처리합니다. `--test`는 한글 대사 10개의 발화와 쉼, 384가지 외모의 JSON 변환과 복원, 구버전 저장 파일의 기본값을 검사합니다. 캐릭터 선택과 플레이에서 F2를 누르고 선택, 적용, 파일 읽기, 취소와 F12 촬영을 시험합니다. 혈통 5종과 머리 모양 4종을 조합한 20개 장면을 `Saved/Validation/face-00.ppm`부터 `face-19.ppm`까지 저장합니다. P로 사진 모드에서 표정 네 가지를 바꾸는 동안 시간이 멈추고 종료 시 정상 진행되는지도 확인합니다.
- 저장된 여정 화면에서는 테스트용 세 번째 칸에 모의 기록을 만들고 숫자 키와 클릭으로 칸을 바꿉니다. F2로 외모를 저장한 뒤 좌표, 소지금, 별고래와 추가 JSON 키 보존, F3으로 새 캐릭터 설정 전환, F6 연습에서 복귀와 이어하기를 검사합니다. `records.ppm`과 `restyled.ppm`은 편집 전후의 기록 화면입니다.
- `Source/Renderer.h`에서는 대화 근접 화면과 F2 편집 화면에 한해 가로·세로 두 배로 장면을 그린 뒤 원래 출력 크기로 줄입니다. UI와 글자는 최종 해상도로 그립니다. 출력이 2,304,000픽셀을 넘거나 가로 또는 세로가 8,192픽셀을 넘을 때와 추가 버퍼를 할당할 수 없을 때는 기본 해상도로 그립니다. 해상도를 바꿀 때 버퍼를 해제하고 다음 인물 화면에서 다시 할당합니다.
- `Source/Scenery.h`는 F4 감상 모드의 카메라와 독립적인 시간, 등불과 음향을 관리합니다. `Valley.h`에서 지형 삼각형에 맞춘 수심과 여섯 물줄기의 낙하 경로를 계산합니다. `Renderer.h`에서 수면을 기준으로 배경을 반사해 가로와 세로가 각각 절반인 별도 화면에 그립니다. HLSL에서 물결 방향과 반사 강도, 거품을 합칩니다. 인물과 효과 입자는 수면 반사 대상에서 제외합니다.
- `--test`에서 F4 전환, 6개 장소별 시작·중간·끝과 조작 안내 1개, 시간대, 화면 표시, 카메라 정지, 기존 위치와 진행도 복귀를 확인합니다. `Starfall.exe --soak-scenery`는 소나기 코스를 3회 순회하며 3,780프레임 동안 해상도를 17번 바꿉니다. 결과는 `Saved/Validation/scenery-soak.log`에 기록합니다.
- `Starfall.exe --scenery`가 끝난 후 `python Tools/Preview.py --scenery`를 실행하면 인물과 메뉴를 제외한 42초짜리 `Starfall-Scenery.mp4`가 만들어집니다. 각 프레임의 카메라 위치와 장면에 포함된 모델을 검사합니다. 검사 기록은 `Saved/Validation/scenery.log`에 남습니다. 인코딩 후 `Saved/Validation/SceneryReel.ppm` 약 5.44GB를 지워도 됩니다.
- `Starfall.exe --soak`는 전체 미리보기를 세 번, 별고래 의뢰를 세 번 반복합니다. 시나리오별로 570프레임 또는 675프레임마다 1600×900과 1280×720을 번갈아 사용해 총 7,470프레임을 처리하고 해상도, 전용 메모리 사용량과 누적 시간을 `Saved/Validation/soak.log`에 기록합니다. 창은 표시하지 않으며 파일로 프레임을 출력하지 않습니다.
- `Starfall.exe --reel`이 종료된 뒤 `python Tools/Preview.py`를 실행하면 38초 미리보기가 생성됩니다. 게임 상태와 카메라를 장면별로 지정해 30fps로 렌더링하고, 재생 이벤트와 합성 음원을 믹스합니다. NumPy와 FFmpeg가 필요하며 원시 프레임에 약 4.93GB를 사용합니다. FFmpeg는 PATH 또는 `Saved/VideoTools` 아래에서 찾습니다.
- `Starfall.exe --combat`이 종료된 뒤 `python Tools/Preview.py --combat`을 실행하면 세 직업의 보스 연습을 담은 45초짜리 `Starfall-Combat.mp4`가 생성됩니다. 직업마다 15초씩 배정하고 테스트에 쓰는 입력을 초당 60회 적용합니다. 전투 시간과 피해량은 `Saved/Validation/combat.log`에 기록됩니다. 1,350프레임의 원본에 약 5.83GB가 필요합니다. 인코딩 후 `Saved/Validation`의 `Reel.ppm`과 `CombatReel.ppm`은 지워도 됩니다.
- `Starfall.exe --song`이 끝난 뒤 `python Tools/Preview.py --song`을 실행하면 45초짜리 `Starfall-Song.mp4`가 생성됩니다. `Source/SongTour.h`의 조작 시뮬레이션으로 처음 위치부터 입장, 휴식, 연주와 보상까지 도중에 위치를 변경하지 않고 실제 게임에서 진행합니다. `Saved/Validation/song.log`와 `SongScore.txt`에 결과와 효과음 이벤트가 기록됩니다. 인코딩 후 약 5.83GB의 `Saved/Validation/SongReel.ppm`은 지워도 됩니다.
- `Starfall.exe --portraits`가 끝난 뒤 `python Tools/Preview.py --portraits`를 실행하면 저장된 여정과 캐릭터 편집, 다섯 혈통과 주민 세 명의 대화를 담은 36초짜리 `Starfall-Portrait.mp4`가 생성됩니다. `Saved/Validation/portraits.log`에 대화 장면과 출력 프레임 수가 기록됩니다. 인코딩 후 1,080프레임 분량의 `Saved/Validation/PortraitReel.ppm` 약 4.67GB는 지워도 됩니다.
- `python Tools/Package.py`로 실행 파일과 필수 리소스, 사용 안내, 의존성 고지를 담은 `Starfall-Win64.zip`을 만듭니다. 저장 데이터는 포함되지 않습니다.

## 날씨와 두 번째 풍경 영상

- `Source/Weather.h`의 `journey`는 야외 186초 주기, `film`은 42초 카메라에 맞춘 곡선입니다. 각 함수가 안개, 빗줄기, 바닥의 물기를 개별적으로 계산합니다. F7의 선택과 상태는 게임과 풍경 감상에서 각각 관리합니다.
- 빗줄기 11,900개를 한 번에 그립니다. `Content/Valley.hlsl`이 각 빗줄기를 카메라 주변의 3차원 공간에서 움직입니다. `Renderer.h`는 비나 물기가 있을 때 빗줄기 방향의 1024×1024 깊이 지도를 추가로 그려 지붕과 다리 아래를 구분합니다. 물웅덩이의 반사 강도는 HDR 알파에 기록하고 후처리 단계에서 화면 안의 색과 깊이로 반사를 추적합니다. 화면 밖에서는 하늘색으로 부드럽게 전환합니다.
- `--test`에서 Tab 코스 전환과 F7, 실내, 전투, 풍경 감상을 포함한 21개 추가 장면과 야외 주기 전체를 검사합니다. `--soak-scenery`에서는 해상도 전환 외에도 빗줄기의 가림 처리 횟수를 검사합니다.
- `Starfall.exe --weather` 실행이 끝나면 `python Tools/Preview.py --weather`로 `Starfall-Weather.mp4`를 만듭니다. 프레임별 강우량은 `Saved/Validation/WeatherLevels.txt`, 천둥과 효과음 시점은 `WeatherScore.txt`, 촬영 검사는 `weather.log`에 기록됩니다. 출력은 1600×900, 30fps, 42초입니다. 인코딩이 끝나면 임시 원본 `Saved/Validation/WeatherReel.ppm` 약 5.44GB를 지워도 됩니다.

## 길과 건축물

- `Tools/Streets.py`는 기존 122개 모델을 내보낸 뒤 별도 난수 시드로 실행합니다. `Valley.h`에서 건물과 그 장식에 동일한 변환 행렬을 적용합니다. 풍차의 장식은 기존 회전축과 각속도를 공유합니다. 건물과 돌다리의 충돌 형상은 바뀌지 않았습니다.
- 길은 `Content/Valley.hlsl`의 `track`에서 가장 가까운 두 점까지의 거리를 이용해 자연석 사이 틈을 계산합니다. `courses`에서 성벽의 줄눈과 왕성 대로의 가장자리 문양을 계산합니다. 젖은 길에는 기존 화면 공간 반사가 적용됩니다.
- 이전 모델 `roseFront`, `archTrim`, `joinery0`부터 `joinery2`, `rearWork`는 기존 메시 팩에 남아 있습니다. 현재 왕성에서는 `VistaLand.inl`의 외관을 사용합니다. `ledge0`과 `ledge1`은 폭포의 식생, `shingle0`과 `shingle1`은 강가 자갈과 수풀입니다. 원본과 호환되지 않는 메시 파일을 빠르게 식별하도록 로드할 때 모델 이름을 확인합니다.
- `--test`에서 장소별 구도를 비교할 때 `Saved/Validation/scenic-00.ppm`부터 `scenic-17.ppm`까지 맑은 코스, `wet-00.ppm`부터 `wet-17.ppm`까지 소나기 코스를 사용합니다. 각 장소마다 시작, 중간, 마지막 장면이 기록됩니다.

## 달숨 정원

- `Source/Basin.h`에 연못 지형, 진입로, 거울 위치와 진행 상태를 정의했습니다. 저장 데이터의 `mirrors`는 낮은 자리부터 두 비트씩 세 거울의 회전 횟수를 저장합니다. 방향이 맞으면 고정합니다. `gardenGuide`는 정원으로 안내하는 상태입니다. 기존 버전 1 기록에 두 값이 없으면 0과 false를 사용합니다.
- `Source/MoonGarden.h`가 모델을 배치하고 빛과 입자를 그립니다. 기둥과 외곽 바위는 길 찾기 격자를 생성하기 전에 충돌 목록에 등록합니다. `Scenery.h`의 정원 감상 모드는 실제 저장 상태와 독립적으로 거울을 움직입니다.
- `--test`의 `verifyGarden`은 마을에서 출발해 거울 세 곳, 중앙 섬, 다시 마을까지 실제 이동 입력으로 걷습니다. 회전 도중 연속 입력, 저장 및 복원, 보상 중복, 거점 이동, 이전 형식과 잘못된 저장값을 검사합니다. 촬영 경로 840프레임의 카메라 충돌을 검사합니다. 화면 테스트에서는 F4와 7, U, M, F, 새 거점 클릭을 검사하고 정원 장면과 안내 화면 16개를 추가로 기록합니다.
- `Starfall.exe --garden` 종료 후 `python Tools/Preview.py --garden`을 실행하면 인물과 화면 안내를 제외한 28초짜리 `Starfall-Garden.mp4`가 생성됩니다. 1600×900, 30fps입니다. 촬영 로그와 효과음 타이밍은 `Saved/Validation/garden.log`와 `GardenScore.txt`에 남습니다. 인코딩 후 임시 원본 `GardenReel.ppm` 약 3.63GB를 지워도 됩니다.
- `Starfall.exe --soak-garden`은 정원 코스를 3회 반복하면서 2,520프레임 동안 해상도를 11번 변경합니다. 카메라 충돌과 배경 외 모델 유입, 수면 반사 검사를 거칩니다. 결과는 `Saved/Validation/garden-soak.log`에 남습니다.

## 아스텔의 첫눈과 자유 비행

- `Source/Solstice.h`는 수레 위치와 집, 가로등, 시장의 변환 행렬을 공유해 겨울 장식을 배치합니다. 여정의 충돌 목록은 그대로 유지됩니다. `Renderer.h`는 렌더링 직전 지형과 배경 모델을 표시해 눈 쌓임을 적용합니다. `Content/Valley.hlsl`에서 경사도, 처마와 나무의 가림, 재질과 바닥 패턴을 조합해 눈 덮인 정도를 결정합니다. 눈송이는 바람과 높이에 따라 움직이고 눈이 그친 뒤에도 지붕의 적설은 유지됩니다.
- 플레이 중 지면을 걸으면 0.86m 간격으로 발자국을 만듭니다. 최근 24개를 순환 저장하며 15초 후 사라집니다. 겨울 설정과 자취는 저장 데이터와 독립적입니다. 사진 모드와 풍경 감상 중에는 플레이 자취의 시간이 멈춥니다.
- `Source/Scenery.h`에서 자유 비행 시작 직전의 카메라 각도와 위치, 화각을 보관합니다. WASD, Q, E로 이동하며 이동량을 0.155m 이하로 나누어 지형과 주요 구조물의 충돌을 검사합니다. 3D 배경 소품 전부에 충돌체가 있는 것은 아닙니다.
- `--test`는 겨울 코스의 카메라 1,260개와 눈의 강도, 실내와 야외 구분, 발자국 생성과 소멸, 날씨 설정 복원, 자유 비행 경계와 복귀를 검사합니다. 겨울 코스, 달숨 정원, 수동 조작 화면을 합쳐 25개 장면을 추가로 저장합니다.
- `Starfall.exe --winter`가 종료된 뒤 `python Tools/Preview.py --winter`를 실행하면 여섯 장면으로 구성된 42초짜리 `Starfall-Winter.mp4`가 생성됩니다. 출력은 1600×900, 30fps입니다. 합성한 6/8박자 연주곡과 게임의 음향 이벤트가 포함됩니다. 촬영 로그는 `Saved/Validation/winter.log`에 남으며 인코딩 후 원본 `WinterReel.ppm` 약 5.44GB를 지워도 됩니다.
- `Starfall.exe --soak-winter`는 겨울 코스를 3회 재생하면서 3,780프레임에 걸쳐 해상도를 17번 바꿉니다. `Saved/Validation/winter-soak.log`에서 수면 반사와 눈이 차단되는 영역의 렌더링 횟수를 확인합니다.

## 풍경 촬영 편집기와 MP4

- `Source/Director.h`의 Sequence는 구도 16개를 담습니다. 구도마다 위치와 각도, 화각, 태양 각도, 날씨, 계절, 정원 상태, 불꽃, 길이와 전환 방식을 저장합니다. 구도 간 거리가 28m 이하이고 상태가 호환되면 최대 10.5cm 간격으로 지형과 구조물을 검사합니다. 이동 가능한 구간에서만 보간하며 회전은 짧은 방향으로 진행합니다.
- `Saved/CameraPath.json`은 임시 파일 작성 후 교체합니다. 읽을 수 없거나 범위를 벗어난 파일은 편집 대상에서 제외하여 보존합니다. `Scenery.h`의 LandscapeTour에서 경로를 재생하며 여정의 시간과 상태는 유지됩니다.
- F11로 촬영할 때 `Source/Movie.h`에서 경로 사본을 `Saved/Films/<숫자>.json`에 저장하고 같은 실행 파일을 숨긴 창으로 시작합니다. `Starfall.exe --film=<숫자>`는 해당 사본으로 영상을 만듭니다. 같은 번호의 완성본이나 작업 중인 파일이 있으면 시작하지 않습니다. 예시 영상은 `Starfall.exe --director`로 `Saved/Validation/Director.mp4`에 만듭니다.
- D3D12에서 읽은 1600×900 RGBA 프레임을 NV12로 변환합니다. Windows Media Foundation이 30fps H.264와 AAC로 인코딩합니다. 카메라 위치와 날씨에 따른 여섯 음원에 불꽃 발사와 폭발을 합성하고, 출력 전후에 음량을 조절합니다. 48kHz 스테레오 1,600샘플씩 한 프레임과 짝지어 기록합니다. 정상 종료할 때만 `.part.mp4`를 최종 파일명으로 바꿉니다.
- `--test`는 예시 카메라 900프레임, 회전 경계, 여관을 가로지르는 동선의 자동 전환, 파일 손상, 구도 교체, 편집 키 입력, 복귀와 저장을 검사합니다. 편집과 일시 정지 장면을 각각 PPM으로 남깁니다. `--test-export`는 여기에 F11 입력을 추가합니다. 별도 프로세스가 `Saved/Validation/Films`에 8초 영상을 만들고 로그에 240프레임 완료를 기록합니다. 부모 프로세스가 끝난 후에도 인코더가 실행될 수 있습니다.

## 별바람 비행항

- `Source/Airship.h`에서 중심 (76, 5.5, 6)의 착륙장과 동쪽 도로를 연결합니다. 가속, 순항, 감속을 거쳐 36초마다 돌아오는 원형 항로의 위치와 자세를 계산합니다. 월드와 영상은 동일한 함수로 기낭, 객실, 회전축과 조명을 배치합니다. `Valley.h`는 남쪽 강과 숲을 플레이 영역 바깥까지 이어 갑니다.
- `Source/Director.h`의 onboard는 6초마다 다른 카메라를 선택합니다. 세 번째 시점은 선체의 변환 행렬을 따라갑니다. 경로 사본은 `route` 값 `starwind`와 계절을 기록합니다. 영상 작업에서만 이 항로를 읽으며, 수동 편집 파일과는 분리합니다.
- `Tools/Starwind.py`는 3박자 24마디의 악기음과 종소리, 프로펠러, 배기음, 바람을 32kHz 스테레오 PCM으로 합성합니다. 게임에서는 재생 위치가 바뀌면 필요한 지점부터 음원을 다시 재생합니다. MP4는 매 프레임의 카메라 위치에 맞게 강과 폭포 소리를 더합니다.
- `Starfall.exe --harbor`와 `Starfall.exe --harbor-snow`는 각각 기본 계절과 겨울 영상을 `Saved/Validation/Harbor.mp4`에 기록합니다. 두 명령은 같은 파일을 사용하므로 첫 결과를 보관한 뒤 다음 명령을 실행하세요.
- `--test`는 시작 위치에서 비행항까지 도보 이동, 2,160프레임의 카메라와 선체 아래 여유 공간, 두 계절의 촬영 경로 파일, 지도 이동과 탑승, 일시 정지와 탐색, 복귀 후 저장 상태를 검사합니다. 기본 18장과 겨울 6장, 지도와 탑승 안내 3장을 남깁니다.

## 별바람 조종석

- `Source/Pilot.h`에서 정박, 이륙, 조종, 귀항, 착륙과 종료를 처리합니다. 지형과 구조물의 배치에 맞춰 2m 간격으로 최저 비행 고도를 계산합니다. 선회에 따라 기울기가 바뀌고 속도에 따라 회전축과 바람 효과가 달라집니다. 여섯 고리의 통과 순서와 소요 시간을 기록하고, 수동과 보조 기록은 `Saved/PilotRecords.json`에 분리합니다.
- `Source/FlightTape.h`는 시점과 선체 위치, 자세, 회전축, 빛고리 상태, 계절과 기상을 초당 30회로 보간합니다. 최근 1,800프레임을 보관하고 F11을 누르면 `Saved/Films/<숫자>.flight.json` 사본으로 별도 인코더를 실행합니다. `--film=<숫자>`는 계기판 없이 영상을 그리고 게임에 포함된 비행선 음악과 효과음을 사용합니다. 같은 번호의 MP4가 있으면 덮어쓰지 않습니다.
- `Starfall.exe --pilot`은 W와 G를 누르는 것에 해당하는 보조 비행을 재현합니다. 자동 이륙, 조종, 갑판 시점, 여섯 고리 통과, 귀항과 착륙을 36초 동안 보여줍니다. 결과는 `Saved/Validation/Pilot.mp4`와 `Saved/Validation/Pilot.flight.json`입니다. 시연은 실제 최고 기록을 갱신하지 않습니다.
- `--test`에서 입력, 조종석 진입과 복귀, 30·60·144Hz 완주, 조기 귀항, 두 기록의 분리, 65초 중 마지막 60초의 보관, 일시 정지, 촬영 데이터 재생과 오류 처리를 확인합니다. 조종 장면 23장을 추가로 기록합니다.

## 달물 나루

- `Source/Skiff.h`가 달물 강의 중심선과 강폭, 중앙 아치, 폭포 앞 연못을 따라 배를 움직입니다. 선체 자세, 좌우 물레바퀴, 거품과 물방울을 속도와 회전량에 맞춥니다. 최근 2.3초의 좌표로 물결을 만들고 `Content/Valley.hlsl`의 40번 재질로 수면에 그립니다. 배, 연꽃등과 풍등은 수면 반사에도 포함합니다.
- `Source/Scenery.h`와 `Source/Main.cpp`가 본편을 멈추고 항해를 실행합니다. 기본 조명은 물길의 위치에 따라 오후부터 해 질 무렵까지 변합니다. 수동 조명은 F10으로 선택합니다. F11은 직전 60초의 선체, 조명, 시점과 수집 기록을 30Hz로 보관한 `.river.json`을 작업 프로세스로 넘깁니다. 일시 정지는 제외합니다. 파도와 풍등, 물레 소리와 수집음은 내보낼 때 다시 생성합니다.
- `Starfall.exe --river`는 자동 항해와 세 시점을 36초간 시연하고 `Saved/Validation/River.mp4`와 `Saved/Validation/River.river.json`을 만듭니다. `--river-winter`는 같은 물길을 겨울 풍경으로 촬영해 안내 없는 `RiverWinter.mp4`와 `RiverWinter.river.json`을 만듭니다. 실제 촬영 작업과 같은 방식으로 안내 없는 영상을 만들려면 항해 데이터를 `Saved/Films`에 사용하지 않은 숫자 이름으로 복사하고 해당 번호로 `--film=번호`를 실행합니다. 이미 있는 MP4는 덮어쓰지 않습니다.
- `--test`는 30·60·144Hz 자동 항해, 수집과 종료, 좌우 경계에서의 선체 및 시야, 아치 아래의 여유 공간, 후진, 일시 정지와 기록 길이, 재생, 손상된 입력을 검사합니다. 돌다리에서 바로 승선한 뒤 G와 F8을 누르고 이전 위치로 돌아가는 과정도 확인합니다. 조작과 시연 장면 23장을 추가합니다.

## 별울림 동굴

- `Source/Grotto.h`는 폭포와 수문 세 개를 지나는 수로, 감속과 통과 제한, 카메라 이동, 동굴 배치와 천구의 작동을 담당합니다. 폭포의 물보라 안에서 야외 지형과 별도 동굴 공간을 전환합니다. 지상 이동과 동굴 항해는 각자 지형에 맞춰 충돌을 판정합니다.
- `Content/Valley.hlsl`의 `vaultLight`는 동굴 벽과 수정, 금속과 문양의 조명을 계산합니다. D3D12 반사 패스에서도 같은 조명을 적용합니다. `Source/Skiff.h`의 항해 파일은 `cavern` 필드로 두 경로를 구별합니다. 이 필드가 없는 기존 녹화는 강으로 재생합니다.
- `Starfall.exe --grotto`는 세 시점으로 36초간 자동 항해하고 `Saved/Validation/Grotto.mp4`와 `Saved/Validation/Grotto.river.json`을 만듭니다. 후자는 강과 동일하게 `--film=번호`로 안내 없이 다시 내보낼 수 있습니다.
- `--test`는 30·60·144Hz 완주, 직접 수문 열기, 가속 상태에서의 통행 제한, 좌우 경계, 후진, 카메라 세 시점과 줌 양 끝, 정지와 재시작, 항해 기록과 재생, 본편 복귀를 확인합니다. 동굴 화면 21장을 기록합니다.

## 별꽃 천구의

- `Source/Orrery.h`의 세 고리는 각각 12칸입니다. 문양의 실제 위치와 회전 중인 표시 각도를 분리해 12시와 1시 사이에서도 가까운 쪽으로 이동합니다. 세 고리를 고정하면 세 겹의 꽃잎과 꽃받침이 펼쳐집니다. 천장과 수면의 빛은 `Content/Valley.hlsl`에서 반사 패스와 함께 계산합니다.
- `Starfall.exe --orrery`는 자동 정렬을 사용해 `Saved/Validation/Orrery.mp4`와 `Saved/Validation/Orrery.river.json`을 생성합니다. 천구의 장면이 들어 있는 녹화는 2판 형식으로 문양, 고정 상태, 회전 각도와 개화 시간을 보관합니다. 일반 수로는 1판 형식으로 저장하며 두 형식을 모두 읽을 수 있습니다.
- `--test`는 각 고리의 12개 위치와 고정 순서 6가지, 30·60·144Hz 완성, 효과음 17회, 일시 정지, 재생, 손상된 입력과 본편으로 돌아오는 과정을 확인합니다. 천구의 조작 및 연출 장면 25장을 추가로 기록합니다.

## 새벽의 열도

- `Source/Dawn.h`가 반경 49m 해역에서 배의 가속과 선회, 암초 충돌, 자동 항해, 시점과 등대 점등을 처리합니다. 물리 계산은 한 단계가 1/120초를 넘지 않도록 나눕니다. 기본 시점에서 마지막 점등 1.7초 뒤에 15초간 궁전으로 카메라가 전환됩니다. V로 다른 시점을 고르면 직접 조종할 수 있습니다.
- `Content/Valley.hlsl`의 `dawnSky`와 `dawnLight`는 공중섬과 건물, 고리를 두른 달, 구름과 일출을 주 화면과 수면 반사에 그립니다. 기존 WAV를 사용합니다.
- `Starfall.exe --dawn`은 36초 분량의 `Saved/Validation/Dawn.mp4`와 `Dawn.river.json`을 기록합니다. 3판 항해 파일은 등대별 점등 시각 세 개를 저장합니다. 1판 강과 동굴, 2판 천구의 녹화도 읽습니다. F11 작업은 안내 없이 같은 항해를 출력합니다.
- `--test`는 30·60·144Hz 자동 항해, 수동 점등 순서 6가지, 일시 정지와 시점, 등대 주변 카메라 46,656곳, 36방향에서 자동 조종으로 복귀, 재생과 손상된 기록 거부, 천구의와의 왕복을 확인하고 21장을 추가로 기록합니다.

## 여명의 궁전

- `Source/Palace.h`는 다리와 회랑 안의 1인칭 이동을 계산합니다. 전후좌우 이동은 한 단계가 최대 0.01초가 되도록 나누어 처리합니다. 두 장치는 어느 쪽부터 작동해도 되며 두 곳을 모두 켜고 바닥의 원에 다가가야 채광창을 열 수 있습니다. 열도에서 상륙한 경우 `Source/Scenery.h`가 이전 배와 등대 상태를 별도로 보관합니다.
- `Tools/Palace.py`에서 창의 한 조각을 만들고 게임에서 16번 배치합니다. 각 조각은 창 둘레에 고정된 축을 기준으로 열립니다. `Content/Valley.hlsl`의 `palaceLight`와 `palaceFloor`가 유리, 석재, 금속과 바닥 반사를 처리합니다. 바깥 바다는 다리 아래 10.7m에 있습니다. 장치음과 발걸음은 기존 WAV를 사용합니다.
- `Starfall.exe --palace`는 `Saved/Validation/Palace.mp4`와 `Palace.river.json`에 36초 자동 탐험을 남깁니다. 4판 녹화에 위치, 시선, 걸음, 문과 장치의 작동 시각을 보관합니다. 1~3판과 같은 F11 작업에서 읽습니다. 궁전에 들어가거나 나갈 때 녹화 구간을 새로 시작합니다.
- `--test`로 30·60·144Hz 탐험과 효과음, 정지, 저장과 재생, 잘못된 이벤트, 문 통과, 장치 순서 두 가지, 1,800회 시점 검사와 36방향 자동 탐험 시작을 확인합니다. 바로 입장, 열도에서 상륙, 배 복원, 본편 복귀를 포함해 23장을 추가로 남깁니다.

## 꽃비의 하늘정원

- `SkyGarden.cmd`는 `Starfall.exe --sky-garden`을 실행합니다. F4에서 O를 입력할 때와 같은 출발대입니다. `Source/Scenery.h`에서 열도와 궁전 상태를 별도로 보관하고, 정원에서 출발대로 돌아가도 두 상태는 유지합니다.
- `Source/Canopy.h`는 고리 3개와 카메라의 위치를 같은 3차원 곡선에서 계산합니다. 13.5초 비행 중 좌우 가속과 감속을 적용하고, 1/120초 이하로 나눈 단계마다 고리 통과 여부를 판단합니다. 착륙 후에는 잔디밭 안에서만 걸을 수 있습니다. 놓친 깃털은 각각 고유한 위치에서 회수합니다.
- `Tools/Canopy.py`의 가지 끝 좌표와 `Source/Canopy.h`의 꽃송이 위치는 같은 식을 사용합니다. 둘 중 하나를 바꿀 때는 두 곳을 함께 수정하세요. 꽃송이 37개가 뿌리 가까운 곳부터 차례로 피어납니다. `Content/Valley.hlsl`에서 구름, 오로라, 달과 꽃잎의 색을 처리합니다. 비행음, 새소리, 발걸음과 개화 효과음에는 기존 WAV를 사용합니다.
- `Starfall.exe --canopy`는 `Saved/Validation/Canopy.mp4`와 `Canopy.river.json`을 생성합니다. 5판 녹화 파일은 이륙·획득·개화 시각과 조종 상태, 도보 위치, 시선, 전경 카메라로 전환한 정도를 기록합니다. F11 영상 작업은 1~5판을 지원합니다.
- `--test`는 30·60·144Hz 비행과 착륙, 비행 중 깃털 획득 조합 8개, 지상 회수, 일시 정지, 카메라 전환과 복귀, 녹화 및 재생, 손상된 녹화 파일 거부, 단축키와 궁전·배 왕복을 검사합니다. `Saved/Validation/cloud-*.ppm`에 23장을 추가로 남깁니다.

## 별빛 항로

- `StarAtlas.cmd`는 `Starfall.exe --star-atlas`로 지도를 엽니다. `Source/StarAtlas.h`의 `Route`가 여섯 장소의 이동, 조작 전환, 지도 복귀와 결말 시간을 관리합니다. `Source/Scenery.h`의 `openAtlas`는 개별 탐험에서 넘어온 장면을 보관합니다. 다른 장소로 이동하면 해당 장면과 녹화 버퍼를 초기화합니다.
- `Journal`은 `Saved/StarAtlas.json`의 `places`에 각 장소의 완료 여부를 여섯 비트로 기록합니다. 저장 직전에 디스크 기록을 다시 읽어 합치고 임시 파일을 쓴 뒤 교체합니다. 손상된 파일과 지원하지 않는 버전은 그대로 둡니다. 테스트와 영상 생성은 사용자의 기록에 접근하지 않습니다.
- `Tools/Atlas.py`로 만든 눈금과 궤도, 나침반 위에 각 장소의 실제 모델을 축소해 놓습니다. `Source/StarAtlas.h`의 `anchor`와 `pick`은 카메라 투영에 맞춰 이름표 위치와 클릭 범위를 계산합니다. 배경과 별빛은 `Content/Valley.hlsl`에서 그리며 소리는 기존 WAV를 사용합니다.
- `Starfall.exe --test`는 30·60·144Hz에서 여섯 장소의 연속 탐험, 카메라, 녹화 구간과 결말을 검사합니다. 다섯 가지 창 크기에서 모형 선택을 검증하고 직접 조작, 일시 정지, 복귀, 완료 기록과 손상된 파일 보호도 확인합니다. `Saved/Validation/atlas-*.ppm`에 화면 22장을 남깁니다.
- `Starfall.exe --atlas-film`은 실제 연속 탐험을 30fps로 진행해 1600×900 영상 6,625프레임을 `Saved/Validation/StarAtlas.mp4`에 기록합니다. `StarAtlas.log`에는 장면 전환 프레임이 남습니다. 렌더링 후 `python Tools/AtlasPreview.py`를 실행하면 FFmpeg로 여덟 챕터가 있는 `Starfall-Atlas.mp4`와 54초 분량의 `Starfall-Atlas-Preview.mp4`를 만듭니다. FFmpeg는 PATH 또는 `Saved/VideoTools`에 두세요.

### 장소별 위치 기록과 나침반

- `Source/AtlasResume.h`의 `Bookmarks`는 완료 정보와 별개로 `Saved/StarAtlas/1.json`부터 `6.json`까지 관리합니다. 입장 시 파일 형식과 장소 번호를 검사하고 물길 범위, 수문과 등대, 고리, 문과 채광창, 비행 중 획득 정보를 검증합니다. 위치와 시선, 배의 속도와 조향, 고리 회전 및 대기 시간 등을 복구합니다. 물결 잔상, 키 입력, 녹화 버퍼는 복원하지 않습니다.
- 각 장소에서 5초 간격, 목표 진행 시점, 일시 정지와 지도 복귀, F4와 창 종료 시점에 저장합니다. 디스크의 수정 시각이 달라졌거나 읽기에 실패한 파일은 덮어쓰지 않습니다. 완료와 재시작은 그 장소의 `state`만 비웁니다. Shift + Enter 감상 중에는 위치 저장을 중지합니다.
- `Source/Interface.h`의 `atlasCompass`가 이동 좌표와 바라보는 방향으로 지형과 목표를 그립니다. 천구의의 바늘과 고정점은 실제 회전각과 목표 눈금을 사용합니다. Tab으로 나침반을 숨길 수 있습니다.
- `Starfall.exe --atlas-compass`는 여섯 장소의 진행 상태를 메모리에서 JSON으로 변환하고 다시 불러와 `Saved/Validation/StarCompass.mp4`에 42초를 녹화합니다. 각 장소의 도움 기능을 사용합니다. 일반 게임의 위치 파일에 접근하지 않습니다. 이후 `python Tools/AtlasPreview.py --compass`를 실행하면 여덟 챕터가 있는 `Starfall-Compass.mp4`를 만듭니다.
- `--test`는 `Saved/Validation`에서 여섯 곳의 위치를 파일로 저장하고 다시 읽습니다. 중단 없이 진행한 384프레임과 비교하고, 감상 중 위치 보존, 개별 초기화, 재개 후 완주, 손상된 기록과 변경된 파일 보호를 검사합니다. 실제 입력 경로에서는 깃털 두 개를 얻은 뒤 F4로 나갔다가 다시 진입해서 F, Tab, P, M을 확인합니다. `resume-*.ppm`에 화면 6장을 남깁니다.

## 별빛 사진관

- `StarStudio.cmd`는 `Starfall.exe --star-studio`를 실행합니다. 별빛 항로 안에서는 F9가 사진관을 열고 닫습니다. `Source/AtlasStudio.h`는 탐험 중인 장면을 복사하고 미리보기용 `water::Skiff`를 별도로 운용합니다. 탐험에 사용하던 `Route`, 위치 기록과 녹화 버퍼의 상태를 유지합니다. 연출은 초당 30단계로 진행하고 뒤로 이동할 때는 출발점부터 목표 프레임까지 다시 계산합니다.
- `Source/Scenery.h`가 카메라 회전과 화각을 반영합니다. `Content/Valley.hlsl`의 `studioFocus`는 초점 위치의 깊이를 읽고 주변 32개 샘플로 흐림을 계산합니다. 노출은 톤 매핑 이전에 적용하고 색감은 이후에 적용합니다. `Source/Renderer.h`에서 화면과 같은 픽셀 경계를 사용해 PNG에 필요한 영역만 넘깁니다.
- `Starfall.exe --studio-prints`는 `Saved/Validation/Prints`에 가로 3840×2160, 세로 2160×3840 PNG를 여섯 장씩 출력합니다. 세로판은 세로 화면으로 다시 렌더링하며 각 장면의 시간과 각도를 따로 설정합니다.
- `Starfall.exe --studio-film`은 여섯 장면을 각 7초씩 촬영해 `Saved/Validation/StarStudio.mp4`에 저장합니다. 기존 WAV로 환경음과 효과음을 재생합니다. 두 생성 작업이 끝난 뒤 `python Tools/StudioAlbum.py`로 사진 ZIP과 챕터가 있는 `Starfall-Studio.mp4`를 만듭니다. 동영상에 챕터를 추가할 때 FFmpeg가 필요합니다.
- `--test`는 시간 이동, 30·60·144Hz 재생, 카메라 범위, 사진 비율 5종과 창 크기 6종, 비행 중 장면 고정, 촬영, 지도 복귀를 검사합니다. 사진관 조작 화면 8장과 비율별 PNG 2장이 `Saved/Validation`에 추가됩니다.

## 별빛 편집실

- `StarReel.cmd`는 `Starfall.exe --star-reel`을 실행합니다. `Source/StarReel.h`의 `atlas::Reel`이 최대 8장면의 순서와 시간을 관리합니다. 편집실 진입 직전의 사진관 상태와 마지막 편집 한 번을 별도로 보관합니다. 예시는 첫 편집 전까지 메모리에만 있습니다.
- `Take`는 사진관 렌즈, 프레임, 연출 방식과 지속 시간을 저장합니다. 직접 탐험한 장면은 스냅숏과 보트 물결도 보관합니다. `restorePoint`의 완료 지점 허용은 사진 복원에만 적용합니다. 위치 이어하기 조건은 그대로입니다. 자동 저장 파일의 버전이나 내용이 잘못됐거나 다른 프로세스에서 갱신했다면 덮어쓰지 않습니다.
- `Renderer`는 바뀐 장면의 미리보기를 프레임마다 한 장씩 320 × 180 텍스처에 그립니다. 사진 프레임의 비율은 썸네일에서도 유지됩니다. 재생과 영상 출력은 같은 30 Hz 샘플러를 사용합니다. 작업을 시작할 때 별도 `.reel.json`을 기록하고 기존 `--film=<번호>` 프로세스가 이 파일을 읽어 H.264와 AAC를 인코딩합니다. 화면과 소리는 게임에 들어 있는 장면과 WAV에서 생성합니다.
- `Source/StarReel.h`의 `formats`가 출력 크기, 비트 전송률과 비율을 정합니다. JSON의 `output` 필드에는 `classic`, `hd`, `uhd`, `scope`, `tall`, `square` 중 하나를 저장합니다. 해당 필드가 없는 기존 파일은 1600 × 900으로 열립니다. 새 작업은 1920 × 1080입니다. 임의의 크기는 허용하지 않습니다.
- `ReelViewport`가 편집실 뷰를 창 안의 16:9 영역에 맞춥니다. 출력 시 숨긴 창의 크기와 별개로 렌더 타깃과 ImGui의 화면 크기를 맞춥니다. 세로와 정사각은 초점 좌표를 다시 계산해 해당 비율로 렌더링합니다. 와이드는 3840 × 2160에서 위아래 280줄씩 제외한 뒤 NV12로 변환합니다. `Movie`의 다른 용도는 기존 900p 규격을 유지합니다.
- `Starfall.exe --test`는 탐색과 순차 재생의 일치, 탐험 24개 구도 복원, 손상·동시 저장 보호, 여섯 규격과 창 크기 변경, 마우스와 키보드 편집을 검사합니다. `--test-reel-export`에서는 F10으로 4K UHD를 선택하고 F11로 예시를 출력합니다. `Saved/Validation/test.log`의 `Reel job` 번호를 확인하고 `Saved/Validation/Films/<번호>.log`의 1080프레임 완료 기록을 기다리세요.
- `python Tools/StudioAlbum.py --reel`은 직전 테스트의 여덟 장면에 챕터를 붙여 `Starfall-Reel-4K.mp4`로 저장합니다. `--source Saved/Validation --job <번호>`를 붙이면 해당 번호의 예시 영상을 사용합니다. 편집실에서 저장한 동일한 예시를 처리할 때는 `--source Saved`를 사용하세요. 규격에 따라 Full HD는 `Starfall-Reel.mp4`, 세로판은 `Starfall-Reel-Vertical.mp4`가 됩니다. FFmpeg는 챕터를 붙일 때만 필요합니다.

## 셰이더 빌드

`Source/BakeShaders.cpp`를 빌드용 도구로 사용해 Direct3D 셰이더 11개를 컴파일합니다. 생성 파일은 CMake 빌드 폴더 아래의 `Starfall/CompiledShaders.cpp`입니다. 실행 파일에 컴파일 결과와 원본을 넣습니다. 배포 파일에 들어 있는 `Content/Valley.hlsl`이 빌드 당시와 바이트 단위로 일치할 때만 내장 결과를 씁니다. 변경된 파일은 실행 시 다시 컴파일합니다. 변경 사항을 배포하려면 게임을 다시 빌드하고 패키징하세요.

실행 로그의 `D3D12 setup`은 렌더러 초기화 소요 시간입니다. 같은 프로그램을 여러 단계에서 사용하므로 정상 배포본의 로그는 `embedded 14, compiled 0`입니다.
