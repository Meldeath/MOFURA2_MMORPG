# 빌드와 검증

## 프로젝트 구성

- [Mofura2](https://github.com/Meldeath/Mofura2) 커밋 `76558323ccbf2d5807c47c2ca8e74a52c26f458e`를 `Engine/` 서브모듈로 사용합니다. 소스 빌드에는 비공개 저장소 읽기 권한이 필요합니다.
- `Build.cmd`는 엔진의 CMake 프로젝트에 `Tools/Project.cmake`로 게임 타깃을 추가합니다. 엔진의 기존 게임 프로젝트를 수정하지 않습니다.
- 독립 C++ 실행 파일에 MofuraRuntime, MofuraRenderer, MofuraRHI, MofuraImGui를 연결했습니다. 엔진의 D3D12RHI, 스왑 체인, CameraView, WAV 로더와 XAudio2 재생기를 사용합니다. 게임 전용 인스턴싱, 그림자와 후처리는 `Source/Renderer.h`와 `Content/Valley.hlsl`에 있습니다.
- 월드와 충돌은 `Valley.h`, 캐릭터 동작과 카메라는 `Actors.h`, 의뢰와 전투는 `Adventure.h`, HUD와 메뉴는 `Interface.h`에서 관리합니다. 에디터용 레벨이나 .mofuraproject 형식을 사용하지 않습니다.

## 빌드

Visual Studio 2026의 C++ 데스크톱 개발 도구와 Windows SDK, CMake 4.2 이상, Git이 필요합니다. 첫 구성 시 엔진 의존성을 다운로드합니다.

```powershell
git submodule update --init Engine
.\Build.cmd
.\Starfall.exe
```

다시 빌드할 때는 `cmake --build Engine/build --config Release --target Starfall --parallel 10`을 사용할 수 있습니다.

## 리소스 재생성

`Content/Atelier.blend`의 52개 오브젝트와 게임용 `Lumen.mesh`는 `Tools/Forge.py`에서 함께 생성합니다. 블렌더 솔리드 뷰에서 색상 속성 Dye를 볼 수 있습니다. 스크립트를 다시 실행하면 두 파일이 교체되므로 수동 편집본은 별도로 보관하세요. `Tools/Score.py`는 Python과 NumPy로 12개 WAV를 만듭니다. 프로젝트 루트에서 실행합니다.

```powershell
blender -b --factory-startup --python-exit-code 1 --python Tools/Forge.py
python Tools/Score.py
```

## 검증 및 영상

- `Starfall.exe --test`는 종료 코드 0으로 성공을 알립니다. 결과는 `Saved/Validation/test.log`, 오류는 `Saved/error.log`에 기록됩니다.
- 테스트는 격자에서 경로를 찾고 캐릭터 조작을 시뮬레이션합니다. 세 직업의 여정과 저장 복원, 사망과 회피, 활공, 무음 XAudio2 재생, 11개 장면, PNG 캡처와 입력 처리를 검사합니다. 테스트용 저장 파일은 `Saved/Validation`에만 씁니다. 창을 숨긴 테스트의 처리 시간은 실제 플레이 프레임 속도를 나타내지 않습니다.
- `Starfall.exe --reel`이 종료된 뒤 `python Tools/Preview.py`를 실행하면 23초 미리보기가 생성됩니다. 게임 상태와 카메라를 장면별로 지정해 30fps로 렌더링하고, 재생 이벤트와 합성 음원을 믹스합니다. NumPy와 FFmpeg가 필요하며 원시 프레임에 약 3GB를 사용합니다. FFmpeg는 PATH 또는 `Saved/VideoTools` 아래에서 찾습니다.
- `python Tools/Package.py`로 실행 파일과 필수 리소스, 사용 안내, 의존성 고지를 담은 `Starfall-Win64.zip`을 만듭니다. 저장 데이터는 포함되지 않습니다.
