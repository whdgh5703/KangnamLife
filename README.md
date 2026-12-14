# KANGNAM LIFE — 강남대학교 캠퍼스 디지털 트윈 게임

강남대학교 캠퍼스를 3D로 옮긴 신입생 1년 생활 게임입니다. 1학기·2학기 퀘스트를 따라 캠퍼스와 건물 내부를 돌아다니고, NPC와 대화하고, 수업·시험·동아리·조별과제·미니게임을 거쳐 엔딩까지 진행합니다.

## 필요 환경

- Windows 10/11
- Unreal Engine **5.7** (Epic Games Launcher)
- Visual Studio 2022 (C++ 게임 개발 워크로드)
- Git LFS (`git lfs install` 한 번 실행)

## 받아서 실행하기

```powershell
git lfs install
git clone https://github.com/whdgh5703/KangnamLife.git
```

1. `KNUDigitalTwin.uproject` 를 더블클릭합니다.
2. "모듈을 다시 빌드할까요?" 창이 뜨면 **예**를 누릅니다. 처음 한 번만 몇 분 걸립니다.
3. 에디터가 열리면 상단의 ▶(Play)로 실행합니다. 시작 맵은 타이틀(`L_Title`)입니다.

## 조작

| 키 | 동작 |
|---|---|
| WASD / 마우스 | 이동 / 시점 |
| E | 상호작용(대화, 달구지 타기, 문 등) |
| Shift | 달리기 |
| Space | 점프 |
| M | 지도(달구지 정류장 이동) |
| Tab | 시간표 |
| P | 핸드폰(메시지·수강정정·시간표) |
| Esc | 설정 |

## 폴더 구성

| 폴더 | 내용 |
|---|---|
| `Source/KNUDigitalTwin` | 게임 C++ 코드(플레이어, 퀘스트, NPC, UI 위젯, 미니게임) |
| `Source/KNUDigitalTwinEditor` | 위젯 블루프린트를 만드는 에디터 모듈 |
| `Content/KNU` | 맵, 캐릭터, 캠퍼스·인테리어 메시, 머티리얼, UI, 오디오, 데이터 테이블 |
| `SourceArt` | 원본 자료(FBX, 이미지, 사운드, 폰트)와 데이터 원본(`SourceArt/Data/knu_data.py`) |
| `Scripts` | 에디터 Python 스크립트(데이터·UI·인테리어 재생성), Blender 스크립트 |

## 데이터·UI 수정 후 다시 만들기

대사, 퀘스트 단계, 퀴즈, 시간표는 `SourceArt/Data/knu_data.py` 에 있습니다. 수정한 뒤 에디터를 닫고 아래처럼 다시 만듭니다(A = 데이터 테이블, B = 위젯).

```powershell
$env:KNU_PHASES = "A,B"
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\KNUDigitalTwin.uproject" -ExecutePythonScript="$PWD\Scripts\knu_setup.py" -unattended -nosplash -nullrhi
```

결과는 `Saved/knu_setup.log` 에 남습니다. 스크립트는 프로젝트 폴더를 스스로 찾으므로 어느 경로에 clone 해도 동작합니다.

## 테스트 플레이(장면부터 바로 시작)

```powershell
powershell -File Scripts\play_from.ps1 group
```

장면: `dining`, `class`, `lab`, `group`, `ending`, `all`. 이 방식이나 `-KNUStartStep=<단계>` 로 시작하면 저장 파일을 덮어쓰지 않습니다.

## 저장소 규칙

- `.uasset`, `.umap` 은 Git LFS로 관리되며 잠금(lock) 가능합니다. 같은 에셋을 동시에 고치지 않도록 `git lfs lock <파일>` 을 사용하세요.
- `Binaries`, `Intermediate`, `Saved`, `DerivedDataCache` 는 생성물이라 올리지 않습니다.

## 사용한 외부 자료와 라이선스

- 폰트 **Pretendard** (Regular/SemiBold/Bold) — © Kil Hyung-jin, SIL Open Font License 1.1. 라이선스 전문: `SourceArt/Fonts/OFL.txt`
- Unreal Engine 5.7 및 Third Person 템플릿 — Epic Games, Unreal Engine EULA
- 그 밖의 모델·사운드·이미지는 팀 자체 제작이거나 이 저장소의 스크립트로 생성한 것입니다. AI 도구를 활용한 부분은 아래에 적었습니다.

## AI 활용 내역

| 대상 | 사용 도구 | 범위 |
|---|---|---|
| 프로그램 코드 (C++, Python, PowerShell) | Claude Code (Anthropic) | `Source/`, `Scripts/`, `SourceArt/` 의 코드 파일. 팀이 정한 요구사항을 바탕으로 작성했고, 팀이 실행·검증하며 수정을 지시했습니다. 각 파일의 시작과 끝에 `[AI: Claude Code]` 주석으로 표시했습니다. |
| 엔진 표준 틀 (`*.Target.cs`, `*.Build.cs`, `KNUDigitalTwin.cpp`) | Unreal Engine 5.7 템플릿 (외부 코드) | `[외부: ...]` 주석으로 표시. `Build.cs` 의 의존 모듈 목록은 Claude Code로 작성 |
| 플레이어·NPC 캐릭터 (디자인, 3D 모델, 애니메이션) | Gemini (Google), Claude (Anthropic), ChatGPT (OpenAI) | `SourceArt/Characters_src` |
| 캠퍼스·건물 3D 모델링 보조 | Claude (Anthropic), Codex (OpenAI) | `SourceArt/Campus`, `SourceArt/Interiors_src` — 지형과 건물 배치는 수치지형도·지도를 참고해 팀이 직접 제작 |
| UI 예시 화면 (기획 참고용, 게임에 미포함) | ChatGPT (OpenAI) | 기획 단계 참고 |
| 기획 보완안(3차 수정안), 게임 내 문장 일부 (퀴즈 선택지·안내 문구·추가 대사 등) | Claude / Claude Code (Anthropic) | 팀 기획서를 분석해 보완안을 제안했고, 게임 문장 중 약 절반은 구현 과정에서 작성 (`SourceArt/Data/knu_data.py`) |
| 배경음악·환경음·효과음·리듬게임 음악, 음식 이미지, UI 아이콘, 지도·타이틀 화면 | Claude Code (Anthropic)로 작성한 Python 생성 스크립트 | `SourceArt/Audio`, `SourceArt/UI` — 팀 기획서·발표자료의 디자인과 팀이 제작한 캠퍼스 모델을 바탕으로 생성 |
| 캐릭터 대기·앉기·식판 들기 애니메이션, NPC 의상 색상, 식판·그릇·음식 3D 모델, 달구지 정류장·동아리 부스 구조물, 정문 지형 보완 메시, 캠퍼스 모델 계단 보정과 머티리얼 설정 | Claude Code (Anthropic)로 작성한 Python 생성 스크립트 | `Scripts/knu_poses.py`, `knu_npc_idle.py`, `knu_food_meshes.py`, `knu_stations.py`, `knu_booths.py`, `knu_gate_fill.py`, `knu_materials.py`, `Scripts/blender/pond_stairs_fix.py` 등 |

게임 기획의 바탕(시나리오·미션 구조·주요 대사·UI 구성, 팀 기획서), 자료 조사, 오류 원인 판단과 수정 방향 결정, 플레이 검증은 팀이 직접 수행했습니다.
