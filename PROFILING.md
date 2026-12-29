# STARFALL 성능 측정

## 플레이 중 끊김 확인

`Starfall.exe`와 각 지역 실행 파일에서 화면 위쪽의 FPS와 프레임 시간을 확인한다.
`Profile.cmd`는 상세 창을 연 상태로 시작한다. 예를 들어 `Profile.cmd --east-watch`는 동쪽 초소를 연다.
일반 플레이는 기존 저장 규칙을 따른다. 저장 데이터와 관계없이 같은 경로를 비교하려면 아래 자동 벤치마크를 사용한다.

| 키 | 기능 |
| --- | --- |
| Ctrl+F3 | FPS → 상세 분석 → 숨기기 → FPS |
| Ctrl+F4 | 현재 화면의 기록을 고정하거나 실시간 보기로 복귀 |
| Ctrl+F5 | 기록을 초기화하고 새 구간 측정 시작 |
| Ctrl+F6 | 현재 보이는 기록을 CSV와 JSON으로 저장 |
| Ctrl+F7 | 현재 기록 중 프레임 시간이 가장 긴 지점으로 이동 |
| [ / ] | 고정된 기록에서 한 프레임씩 앞뒤로 이동 |

플레이가 끊기면 Ctrl+F7을 누른 뒤 전후 프레임의 CPU 단계와 GPU 패스 비용을 비교한다.
화면을 고정해도 게임은 계속 진행하며 최신 600프레임은 별도로 갱신한다. 저장하면 고정해 둔 시점의 데이터가 남는다.
사진을 찍을 때는 프로파일러를 사진에서 제외한다. 표시를 끄면 기본적으로 기록도 초기화된다.

- `--fps`는 간단한 FPS 표시, `--profiler`는 상세 표시, `--no-fps`는 표시 끄기로 시작한다.
- `--profile-csv`는 표시가 꺼져 있어도 측정하며 정상 종료 시 최신 600프레임을 저장한다.
- `--profile-hz 120`은 그래프의 목표 시간을 8.33ms로 설정한다. 기본은 60Hz, 16.67ms다. 게임의 FPS 제한은 그대로 유지된다.

## 최적화 전후 비교

1. 동일한 PC에서 다른 GPU 작업을 닫고 `Benchmark.cmd`를 실행한다. 기본 설정은 1600×900, 표시창 끄기, 60Hz 기준이다.
2. 최적화한 게임을 빌드하고 같은 명령을 다시 실행한다.
3. `Saved/Validation/Profiling/Comparison-*.csv`를 연다. 장면, 해상도, 표시 모드, 측정 길이, 목표 시간이 일치하는 직전 실행과 비교한다. 첫 실행은 변화율이 비어 있다.
4. `FpsDeltaPct`는 양수, `P95DeltaPct`는 음수이면 개선이다. 평균 FPS와 1% low를 함께 보고 편차가 크면 같은 명령을 여러 번 반복한다. 동일한 실행 조건에서 생기는 자연 변동도 포함된다.

PowerShell에서 프로젝트 루트를 기준으로 실행한다.

```powershell
.\Benchmark.cmd -Scenario all
.\Benchmark.cmd -Scenario east-watch -Preview
.\Benchmark.cmd -Scenario belfry -LowResolution -Hz 120
.\Starfall.exe --benchmark --capital --profiler
.\Starfall.exe --benchmark --redmoon --profile-720p
```

| 장면 | 자동 동작 |
| --- | --- |
| capital | 연무 왕도 남문에서 성 안으로 이동 |
| east-watch | 동쪽 초소로 향하는 다리에서 동료와 이동 |
| belfry | 종탑 레이드 전투와 파티 스킬 사용 |
| redmoon | 적월 대륙으로 이동한 뒤 지상 탐험 |

각 장면은 별도의 숨김 창에서 1/60초 고정 시뮬레이션으로 실행한다. 일반 플레이의 8ms 프레임 제한은 해제한다.
저장된 여정을 불러오거나 저장하지 않는다. 준비 60프레임 이후 300프레임을 집계한다. `-LowResolution`은 1280×720이다.
`-Preview`는 상세 창을 켜고 별도의 마지막 프레임에서 PNG를 저장한다. 화면 표시 비용은 측정에 포함되며 PNG 읽기와 압축은 측정 후에 수행한다.
숨김 창의 표시 대기와 실제 플레이 환경은 다를 수 있다.

## 기록 해석

- 그래프는 현재 위치 주변 최대 180개 프레임을 표시한다. 가로선은 목표 시간, 흰 세로선은 선택한 프레임이다. 주황색은 목표 초과, 빨간색은 그래프 범위 초과다.
- 실시간 FPS는 최근 약 0.5초간의 화면 제출 반환 간격을 사용한다. 벤치마크 결과 화면과 JSON의 평균 FPS는 전체 유효 프레임 수를 실제 경과 시간으로 나눈 값이다. 1% low는 가장 느린 1%의 평균 프레임 시간을 FPS로 환산한다. P95와 P99는 프레임 시간의 95, 99백분위다.
- CSV는 프레임별 기록이고 JSON은 구간 요약이다. `samples`는 각 항목의 유효 표본 수다. 날씨나 수면 반사 등 선택적으로 실행되는 패스는 실행된 프레임만 평균에 반영된다.
- `Frame limiter`는 게임의 의도적인 대기, `Simulation`은 업데이트, `Build scene`은 장면 구성, `Pose + upload`는 캐릭터 포즈와 버퍼 준비, `Record CPU`는 GPU 명령 기록, `Present CPU`는 화면 제출에 걸린 CPU 시간이다. `Slot busy`는 명령 목록 재사용을 시작할 때 직전 펜스가 아직 완료되지 않았으면 1이다. `Slot reset`에는 이때 발생하는 대기가 포함된다.
- `Draws`는 UI를 제외한 장면 그리기 명령 수다. `Instances`는 배치에 올린 인스턴스 수, `Actors`는 스킨 메시 캐릭터 수다.
- GPU 시간은 D3D12 타임스탬프로 측정한 장면 패스와 HUD의 합이다. 화면 제출과 이미지 파일 저장은 제외한다. 명령 목록별 펜스 완료 후 원래 프레임 번호에 연결한다. GPU 정보가 없으면 화면에 `--`를 표시하고 CSV에는 빈칸을 남긴다.
- `Sky + terrain`은 하늘과 대륙의 동적 지형, `Opaque world`는 건물, 식생과 일반 불투명 배치 등을 포함한다. CPU와 GPU는 겹쳐 실행되고 패스별 CPU는 명령 기록 시간에 포함되므로 각 열을 더해서 전체 프레임 시간으로 사용하지 않는다.

## 개발자 확인

```powershell
.\Build.cmd
cmake --build Engine/build --config Release --target StarfallProfilerSmoke
ctest --test-dir Engine/build -C Release -R '^StarfallProfilerSmoke$' --output-on-failure
```
