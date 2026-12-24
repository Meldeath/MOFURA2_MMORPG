# 빌드와 검증

## 프로젝트 구성

- [Mofura2](https://github.com/Meldeath/Mofura2) 커밋 `76558323ccbf2d5807c47c2ca8e74a52c26f458e`를 `Engine/` 서브모듈로 사용합니다. 소스 빌드에는 비공개 저장소 읽기 권한이 필요합니다.
- `Build.cmd`는 엔진의 CMake 프로젝트에 `Tools/Project.cmake`로 게임 타깃을 추가합니다. 엔진의 기존 게임 프로젝트를 수정하지 않습니다.
- 독립 C++ 실행 파일에 MofuraRuntime, MofuraRenderer, MofuraRHI, MofuraImGui를 연결했습니다. 엔진의 D3D12RHI, 스왑 체인, CameraView, WAV 로더와 XAudio2 재생기를 사용합니다. 게임 전용 인스턴싱, 그림자와 후처리는 `Source/Renderer.h`와 `Content/Valley.hlsl`에 있습니다.
- 월드와 충돌은 `Valley.h`, A* 길 찾기와 경로 단순화는 `Navigation.h`, 캐릭터 동작과 카메라는 `Actors.h`, 주민 동선은 `Town.h`, 풍등과 불꽃은 `Festival.h`, 의뢰와 전투는 `Adventure.h`, HUD와 메뉴는 `Interface.h`에서 관리합니다. 에디터용 레벨이나 .mofuraproject 형식을 사용하지 않습니다.

## 빌드

Visual Studio 2026의 C++ 데스크톱 개발 도구와 Windows SDK, CMake 4.2 이상, Git이 필요합니다. 첫 구성 시 엔진 의존성을 다운로드합니다.

```powershell
git submodule update --init Engine
.\Build.cmd
.\Starfall.exe
```

다시 빌드할 때는 `cmake --build Engine/build --config Release --target Starfall --parallel 10`을 사용할 수 있습니다.

## 리소스 재생성

`Content/Atelier.blend`의 167개 오브젝트와 게임용 `Lumen.mesh`는 `Tools/Forge.py`에서 함께 생성합니다. 실내 모델과 별고래는 이 스크립트에서 호출하는 `Tools/Interiors.py`에, 혈통별 얼굴과 머리, 표정과 손 인사용 모델은 `Tools/Portraits.py`에 정의되어 있습니다. `Tools/Landscape.py`가 돌다리와 성문 등 9종을 만들고 `Tools/Streets.py`가 건축 장식, 강변 식생, 낙엽 등 18종을 덧붙입니다. `Tools/MoonGarden.py`는 정원 모델 12종을, `Tools/Solstice.py`는 겨울 장식 7종을 추가합니다. `Tools/Harbor.py`는 기낭, 선실, 프로펠러, 시계탑, 정박장, 유도등, 기중기와 화물 8종을 추가합니다. 블렌더 솔리드 뷰에서 색상 속성 Dye를 볼 수 있습니다. 스크립트를 다시 실행하면 두 파일이 교체되므로 수동 편집본은 별도로 보관하세요. `Tools/Score.py`로 기존 음원 27개를, `Tools/Ambience.py`로 풀밭의 바람, 폭포, 종소리, 빗소리와 천둥을 만듭니다. `Tools/GroveSound.py`의 정원 음악과 효과음 4개, `Tools/WinterScore.py`의 겨울 연주곡과 효과음 4개, `Tools/Starwind.py`의 비행선 음악과 효과음을 담은 1개 파일을 합쳐 총 41개 WAV를 사용합니다. Python과 NumPy가 필요합니다. 프로젝트 루트에서 실행합니다.

```powershell
blender -b --factory-startup --python-exit-code 1 --python Tools/Forge.py
python Tools/Score.py
python Tools/Ambience.py
python Tools/GroveSound.py
python Tools/WinterScore.py
python Tools/Starwind.py
```

## 검증 및 영상

- `Starfall.exe --test`는 종료 코드 0으로 성공을 알립니다. 결과는 `Saved/Validation/test.log`, 오류는 `Saved/error.log`에 기록됩니다.
- 테스트는 격자에서 경로를 찾고 캐릭터 조작을 시뮬레이션합니다. 주민 20명의 이동, 3단계 배달과 보상, 이전 저장 파일 호환, 동료 대형과 위험 범위 이탈, 잔치 발사 및 폭발음 각 18회, 세 직업의 16개 의뢰와 저장 복원, 3개 저장 칸과 덮어쓰기 확인, 540개 카메라 방향, 장애물 우회, 회피와 낙성, 기술 적중 시점, 부활과 착륙, 178개 장면, 사진과 초상화 PNG 2개, 입력 처리를 검사합니다. 오디오 장치가 있으면 XAudio2 무음 재생을 확인하고, 없으면 그 항목을 SKIP으로 남깁니다. 테스트용 저장 파일은 `Saved/Validation`에만 씁니다. 창을 숨긴 테스트의 처리 시간은 실제 플레이 프레임 속도를 나타내지 않습니다.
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
- 왕성 장미창과 기둥은 `roseFront`, 성문은 `archTrim`, 건물은 `joinery0`부터 `joinery2`, `rearWork`입니다. `ledge0`과 `ledge1`은 폭포의 식생, `shingle0`과 `shingle1`은 강가 자갈과 수풀입니다. 원본과 호환되지 않는 메시 파일을 빠르게 식별하도록 로드할 때 모델 이름을 확인합니다.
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
