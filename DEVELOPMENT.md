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

`Content/Atelier.blend`의 113개 오브젝트와 게임용 `Lumen.mesh`는 `Tools/Forge.py`에서 함께 생성합니다. 실내 모델과 별고래는 이 스크립트에서 호출하는 `Tools/Interiors.py`에, 혈통별 얼굴과 머리, 표정과 손 인사용 모델은 `Tools/Portraits.py`에 정의되어 있습니다. 블렌더 솔리드 뷰에서 색상 속성 Dye를 볼 수 있습니다. 스크립트를 다시 실행하면 두 파일이 교체되므로 수동 편집본은 별도로 보관하세요. `Tools/Score.py`는 Python과 NumPy로 27개 WAV를 만듭니다. 프로젝트 루트에서 실행합니다.

```powershell
blender -b --factory-startup --python-exit-code 1 --python Tools/Forge.py
python Tools/Score.py
```

## 검증 및 영상

- `Starfall.exe --test`는 종료 코드 0으로 성공을 알립니다. 결과는 `Saved/Validation/test.log`, 오류는 `Saved/error.log`에 기록됩니다.
- 테스트는 격자에서 경로를 찾고 캐릭터 조작을 시뮬레이션합니다. 주민 20명의 이동, 3단계 배달과 보상, 이전 저장 파일 호환, 동료 대형과 위험 범위 이탈, 잔치 발사 및 폭발음 각 18회, 세 직업의 16개 의뢰와 저장 복원, 3개 저장 칸과 덮어쓰기 확인, 540개 카메라 방향, 장애물 우회, 회피와 낙성, 기술 적중 시점, 부활과 착륙, 66개 장면, 사진과 초상화 PNG 2개, 입력 처리를 검사합니다. 오디오 장치가 있으면 XAudio2 무음 재생을 확인하고, 없으면 그 항목을 SKIP으로 남깁니다. 테스트용 저장 파일은 `Saved/Validation`에만 씁니다. 창을 숨긴 테스트의 처리 시간은 실제 플레이 프레임 속도를 나타내지 않습니다.
- 전투 테스트는 세 직업의 3연타와 중단, 30·60·120Hz에서의 투사체 적중, 동료의 타격 지연, 돌진, 완벽 회피와 한 번만 적용되는 반격을 검사합니다. F6 연습은 직업별 승리와 패배, 재도전, 마우스 대형 변경, 전투 도움말과 시간 정지, 캐릭터 선택 복귀 및 저장 파일 보존을 확인합니다.
- 실내 이동과 충돌, 장면 배치는 `Source/Halls.h`, 의뢰와 보상 및 실내 진행은 `Source/Adventure.h`에 있습니다. `--test`로 실내 충돌 72개 방향과 카메라 288개 방향, 출발부터 왕성까지 이동, 잘못된 음과 시범 재생, 중복 보상 방지, 과거 저장 버전 및 실내에서 저장한 좌표, 마우스와 숫자 키 연주를 검사합니다.
- 외모와 표정 계산은 `Source/Portrait.h`, 캐릭터 자세와 인물 카메라는 `Source/Actors.h`, 눈동자와 입 모양은 `Content/Valley.hlsl`에서 처리합니다. `--test`는 한글 대사 10개의 발화와 쉼, 384가지 외모의 JSON 변환과 복원, 구버전 저장 파일의 기본값을 검사합니다. 캐릭터 선택과 플레이에서 F2를 누르고 선택, 적용, 파일 읽기, 취소와 F12 촬영을 시험합니다. 혈통 5종과 머리 모양 4종을 조합한 20개 장면을 `Saved/Validation/face-00.ppm`부터 `face-19.ppm`까지 저장합니다. P로 사진 모드에서 표정 네 가지를 바꾸는 동안 시간이 멈추고 종료 시 정상 진행되는지도 확인합니다.
- `Source/Renderer.h`에서는 대화 근접 화면과 F2 편집 화면에 한해 가로·세로 두 배로 장면을 그린 뒤 원래 출력 크기로 줄입니다. UI와 글자는 최종 해상도로 그립니다. 출력이 2,304,000픽셀을 넘거나 가로 또는 세로가 8,192픽셀을 넘을 때와 추가 버퍼를 할당할 수 없을 때는 기본 해상도로 그립니다. 해상도를 바꿀 때 버퍼를 해제하고 다음 인물 화면에서 다시 할당합니다.
- `Starfall.exe --soak`는 전체 미리보기를 세 번, 별고래 의뢰를 세 번 반복합니다. 시나리오별로 570프레임 또는 675프레임마다 1600×900과 1280×720을 번갈아 사용해 총 7,470프레임을 처리하고 해상도, 전용 메모리 사용량과 누적 시간을 `Saved/Validation/soak.log`에 기록합니다. 창은 표시하지 않으며 파일로 프레임을 출력하지 않습니다.
- `Starfall.exe --reel`이 종료된 뒤 `python Tools/Preview.py`를 실행하면 38초 미리보기가 생성됩니다. 게임 상태와 카메라를 장면별로 지정해 30fps로 렌더링하고, 재생 이벤트와 합성 음원을 믹스합니다. NumPy와 FFmpeg가 필요하며 원시 프레임에 약 4.93GB를 사용합니다. FFmpeg는 PATH 또는 `Saved/VideoTools` 아래에서 찾습니다.
- `Starfall.exe --combat`이 종료된 뒤 `python Tools/Preview.py --combat`을 실행하면 세 직업의 보스 연습을 담은 45초짜리 `Starfall-Combat.mp4`가 생성됩니다. 직업마다 15초씩 배정하고 테스트에 쓰는 입력을 초당 60회 적용합니다. 전투 시간과 피해량은 `Saved/Validation/combat.log`에 기록됩니다. 1,350프레임의 원본에 약 5.83GB가 필요합니다. 인코딩 후 `Saved/Validation`의 `Reel.ppm`과 `CombatReel.ppm`은 지워도 됩니다.
- `Starfall.exe --song`이 끝난 뒤 `python Tools/Preview.py --song`을 실행하면 45초짜리 `Starfall-Song.mp4`가 생성됩니다. `Source/SongTour.h`의 조작 시뮬레이션으로 처음 위치부터 입장, 휴식, 연주와 보상까지 도중에 위치를 변경하지 않고 실제 게임에서 진행합니다. `Saved/Validation/song.log`와 `SongScore.txt`에 결과와 효과음 이벤트가 기록됩니다. 인코딩 후 약 5.83GB의 `Saved/Validation/SongReel.ppm`은 지워도 됩니다.
- `Starfall.exe --portraits`가 끝난 뒤 `python Tools/Preview.py --portraits`를 실행하면 캐릭터 편집, 다섯 혈통과 주민 세 명의 대화를 담은 36초짜리 `Starfall-Portrait.mp4`가 생성됩니다. `Saved/Validation/portraits.log`에 대화 장면과 출력 프레임 수가 기록됩니다. 인코딩 후 1,080프레임 분량의 `Saved/Validation/PortraitReel.ppm` 약 4.67GB는 지워도 됩니다.
- `python Tools/Package.py`로 실행 파일과 필수 리소스, 사용 안내, 의존성 고지를 담은 `Starfall-Win64.zip`을 만듭니다. 저장 데이터는 포함되지 않습니다.
