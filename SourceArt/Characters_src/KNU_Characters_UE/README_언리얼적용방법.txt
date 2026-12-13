강남대 디지털트윈 캐릭터 - 언리얼 엔진용 FBX
=================================================

[구성]
  Player/SK_Player.fbx  - 플레이어(주인공), 과잠바  [정점 47,969]
  NPC/SK_NPC_M01_AllBlack.fbx  - NPC 남 01: 올블랙 (반팔·반바지, 헤드폰, 선글라스)  [정점 48,908]
  NPC/SK_NPC_M02_BlackTeeWhiteShorts.fbx  - NPC 남 02: 블랙티 + 흰 반바지 (흰 헤드폰, 선글라스)  [정점 48,908]
  NPC/SK_NPC_M03_PastelTeeDenim.fbx  - NPC 남 03: 파스텔 티 + 청반바지  [정점 40,629]
  NPC/SK_NPC_M04_BlackHoodieCargo.fbx  - NPC 남 04: 검정 후드 + 베이지 카고 (체인, 선글라스)  [정점 44,451]
  NPC/SK_NPC_M05_WhiteTeeCapCargo.fbx  - NPC 남 05: 흰 티 + 갈색 카고 반바지 + 볼캡  [정점 42,095]
  NPC/SK_NPC_M06_GrayHoodie.fbx  - NPC 남 06: 회색 후드 + 검정 카고  [정점 43,855]
  NPC/SK_NPC_F01_AllBlack.fbx  - NPC 여 01: 올블랙 (반팔·반바지, 헤드폰, 선글라스)  [정점 49,058]
  NPC/SK_NPC_F02_BlackTeeWhiteShorts.fbx  - NPC 여 02: 블랙티 + 흰 반바지 (흰 헤드폰, 선글라스)  [정점 49,058]
  NPC/SK_NPC_F03_PastelTeeDenim.fbx  - NPC 여 03: 파스텔 티 + 청반바지  [정점 40,779]
  NPC/SK_NPC_F04_BlackHoodieCargo.fbx  - NPC 여 04: 검정 후드 + 베이지 카고 (체인, 선글라스)  [정점 44,601]
  NPC/SK_NPC_F05_WhiteTeeCapCargo.fbx  - NPC 여 05: 흰 티 + 갈색 카고 반바지 + 볼캡  [정점 42,095]
  NPC/SK_NPC_F06_GrayHoodie.fbx  - NPC 여 06: 회색 후드 + 검정 카고  [정점 44,005]
  Preview/  - 미리보기 이미지

[공통 사양]
- 키 약 156 cm (Blender 1 m = 언리얼 100 cm, 임포트 스케일 1.0 그대로)
- 모든 캐릭터가 같은 뼈대 (UE 마네킹식 이름, 20개):
  root, pelvis, spine_01, spine_02, neck_01, head,
  clavicle/upperarm/lowerarm/hand _l·_r, thigh/calf/foot _l·_r
- 애니메이션: 제자리 걷기 루프 1개 (Walk, 30fps, 24프레임 = 0.8초, 루트모션 없음)
- 재질: 텍스처 없이 기본 색만 (임포트 시 머티리얼 자동 생성)
- 블렌더 기준 정면 = -Y

[언리얼 적용 방법 (UE 5.x)]
1. 콘텐츠 브라우저에 Player 폴더의 SK_Player.fbx를 끌어다 놓기
   - Skeletal Mesh: 켜기 / Import Animations: 켜기
   - Skeleton: 비워 두기 (SK_Player_Skeleton 이 새로 만들어짐)
2. NPC 폴더의 FBX 12개를 한꺼번에 끌어다 놓기
   - Skeleton 칸에 1번에서 만든 SK_Player_Skeleton 지정
     -> 13개 캐릭터가 뼈대 하나를 공유해서 걷기 애니메이션 하나로 전부 움직임
   - Import Animations는 꺼도 됨 (걷기는 1번에서 이미 들어옴)
3. 캐릭터 블루프린트의 Mesh 컴포넌트
   - Location Z: -78 정도 (캡슐 반높이에 맞춰 발이 바닥에 닿게)
   - Rotation Z(Yaw): -90  (블렌더에서 만든 캐릭터가 언리얼 정면 +X를 보게)
   - Animation Mode: Use Animation Asset -> Walk 지정 (또는 Animation Blueprint에서 사용)
4. 캡슐 크기 권장: Radius 34, Half Height 78

[참고]
- 캐릭터 1개당 정점 약 4~5만 개 (양털 머리가 대부분). NPC를 많이 띄우면 LOD 생성 권장
  (스켈레탈 메시 열기 -> LOD Settings -> Number of LODs 3 정도)
- 원본 Blender 파일: 캐릭터_v07_K위치수정.blend (씬 NPC_캐릭터)
