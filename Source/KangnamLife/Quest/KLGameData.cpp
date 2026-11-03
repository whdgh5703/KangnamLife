// Copyright KangnamLife Team. All Rights Reserved.

#include "Quest/KLGameData.h"

#define LOCTEXT_NAMESPACE "KLGameData"

namespace
{
	FKLQuestTarget Target(const TCHAR* Id, const FText& DisplayName)
	{
		FKLQuestTarget Result;
		Result.Id = FName(Id);
		Result.DisplayName = DisplayName;
		return Result;
	}

	FKLDialogueLine Line(const FText& Text, const FText& Speaker = FText::GetEmpty())
	{
		FKLDialogueLine Result;
		Result.Speaker = Speaker;
		Result.Text = Text;
		return Result;
	}

	FKLQuestStep Step(const FText& MissionLabel, const FText& Objective, EKLObjectiveType Type, TArray<FKLQuestTarget> Targets)
	{
		FKLQuestStep Result;
		Result.MissionLabel = MissionLabel;
		Result.Objective = Objective;
		Result.Type = Type;
		Result.Targets = MoveTemp(Targets);
		return Result;
	}
}

void UKLGameData::ResetToDefaults()
{
	Steps.Reset();

	const FText Start = LOCTEXT("Start", "START");
	const FText Mission01 = LOCTEXT("Mission01", "MISSION 01");
	const FText Mission02 = LOCTEXT("Mission02", "MISSION 02");
	const FText Mission03 = LOCTEXT("Mission03", "MISSION 03");
	const FText Mission04 = LOCTEXT("Mission04", "MISSION 04");
	const FText Mission05 = LOCTEXT("Mission05", "MISSION 05");
	const FText Mission06 = LOCTEXT("Mission06", "MISSION 06");
	const FText Mission07 = LOCTEXT("Mission07", "MISSION 07");

	const FKLQuestTarget GateGuide = Target(TEXT("Guide_Gate"), LOCTEXT("GateGuide", "정문 안내원"));
	const FKLQuestTarget MainGuide = Target(TEXT("Guide_Main"), LOCTEXT("MainGuide", "본관 안내원"));

	// START: gate
	{
		FKLQuestStep S = Step(Start, LOCTEXT("TalkGateGuide", "정문 안내원과 대화하기"), EKLObjectiveType::Talk, { GateGuide });
		S.StartMessage = LOCTEXT("Welcome", "강남대학교에 오신 것을 환영합니다!");
		S.Dialogue.Add(Line(LOCTEXT("GateGuide1", "강남대학교에 온 걸 환영해! 신입생이구나?")));
		S.Dialogue.Add(Line(LOCTEXT("GateGuide2", "먼저 본관에 가서 학생증을 발급받고 학교 안내를 받아 봐.")));
		Steps.Add(S);
	}
	{
		FKLQuestStep S = Step(Start, LOCTEXT("GoMain", "본관으로 이동하기"), EKLObjectiveType::Talk, { MainGuide });
		S.Dialogue.Add(Line(LOCTEXT("MainGuide1", "학생증 발급을 도와줄게.")));
		S.Dialogue.Add(Line(LOCTEXT("MainGuide2", "그리고 저쪽 컴퓨터에서 오늘 수업 시간표도 확인해 봐.")));
		Steps.Add(S);
	}

	// MISSION 01: main building
	{
		FKLQuestStep S = Step(Mission01, LOCTEXT("GetStudentId", "행정실에서 학생증 발급받기"), EKLObjectiveType::Talk,
			{ Target(TEXT("Admin"), LOCTEXT("Admin", "행정실 직원")) });
		S.Dialogue.Add(Line(LOCTEXT("Admin1", "신입생이시죠? 잠시만요... 여기 학생증 나왔습니다.")));
		S.GrantItems.Add(KLItems::StudentId);
		S.CompleteMessage = LOCTEXT("GotStudentId", "획득: 학생증");
		Steps.Add(S);
	}
	{
		FKLQuestStep S = Step(Mission01, LOCTEXT("CheckTimetable", "본관 컴퓨터에서 시간표 확인하기"), EKLObjectiveType::Interact,
			{ Target(TEXT("Computer_Main"), LOCTEXT("Computer", "본관 컴퓨터")) });
		S.GrantItems.Add(KLItems::Timetable);
		S.CompleteMessage = LOCTEXT("Mission01Done", "MISSION 01 완료! 획득: 시간표 (TAB으로 다시 보기)");
		Steps.Add(S);
	}

	// MISSION 02: campus tour
	{
		FKLQuestStep S = Step(Mission02, LOCTEXT("TalkMainAgain", "본관 안내원에게 다시 말 걸기"), EKLObjectiveType::Talk, { MainGuide });
		S.Dialogue.Add(Line(LOCTEXT("Tour1", "학교가 처음이지? 앞으로 자주 다닐 건물들이 어디 있는지 알아두면 좋을 거야.")));
		S.Dialogue.Add(Line(LOCTEXT("Tour2", "학교를 한 바퀴 돌면서 건물들을 하나씩 방문해 봐!")));
		Steps.Add(S);
	}
	{
		// TODO: the design document lists 7 buildings but names only 5
		FKLQuestStep S = Step(Mission02, LOCTEXT("Tour", "캠퍼스 건물 탐방하기"), EKLObjectiveType::VisitAll, {
			Target(TEXT("Visit_Main"), LOCTEXT("VisitMain", "본관")),
			Target(TEXT("Visit_Library"), LOCTEXT("VisitLibrary", "도서관")),
			Target(TEXT("Visit_Engineering"), LOCTEXT("VisitEngineering", "이공관")),
			Target(TEXT("Visit_Gyeongcheon"), LOCTEXT("VisitGyeongcheon", "경천관")),
			Target(TEXT("Visit_Shalom"), LOCTEXT("VisitShalom", "샬롬관"))
		});
		S.CompleteMessage = LOCTEXT("TourDone", "모든 건물을 방문했습니다!");
		Steps.Add(S);
	}

	// MISSION 03: report back
	{
		FKLQuestStep S = Step(Mission03, LOCTEXT("ReportTour", "본관 안내원에게 탐방 완료 보고하기"), EKLObjectiveType::Talk, { MainGuide });
		S.Dialogue.Add(Line(LOCTEXT("Report1", "잘했어! 이제 학교 건물 위치는 어느 정도 익혔겠지?")));
		S.Dialogue.Add(Line(LOCTEXT("Report2", "곧 첫 수업이 시작되니까 도서관에 가서 전공책을 빌려 와.")));
		S.CompleteMessage = LOCTEXT("Mission02Done", "MISSION 02 완료!");
		Steps.Add(S);
	}

	// MISSION 04: library
	const FKLQuestTarget Librarian = Target(TEXT("Librarian"), LOCTEXT("Librarian", "도서관 사서"));
	{
		FKLQuestStep S = Step(Mission04, LOCTEXT("FindBook", "도서관 책장에서 전공책 찾기"), EKLObjectiveType::Interact,
			{ Target(TEXT("Book_Major"), LOCTEXT("MajorBook", "전공책")) });
		S.CompleteMessage = LOCTEXT("FoundBook", "전공책을 찾았습니다. 대출 데스크로 가져가세요.");
		Steps.Add(S);
	}
	{
		FKLQuestStep S = Step(Mission04, LOCTEXT("BorrowBook", "대출 데스크에서 학생증 보여주고 대출하기"), EKLObjectiveType::Talk, { Librarian });
		S.RequiredItems.Add(KLItems::StudentId);
		S.MissingItemsDialogue.Add(Line(LOCTEXT("NoStudentId", "대출하려면 학생증이 필요해요.")));
		S.Dialogue.Add(Line(LOCTEXT("Borrow1", "학생증 확인했습니다. 대출 처리됐어요.")));
		S.Dialogue.Add(Line(LOCTEXT("Borrow2", "수업까지 시간이 좀 남았네! 학생식당에서 점심을 먹고 가는 건 어때?")));
		S.GrantItems.Add(KLItems::MajorBook);
		S.CompleteMessage = LOCTEXT("Mission04Done", "MISSION 04 완료! 획득: 전공책");
		Steps.Add(S);
	}

	// MISSION 05: cafeteria
	{
		FKLQuestStep S = Step(Mission05, LOCTEXT("Kiosk", "학생식당 키오스크에서 메뉴 고르기"), EKLObjectiveType::Interact,
			{ Target(TEXT("Kiosk"), LOCTEXT("KioskName", "키오스크")) });
		Steps.Add(S);
	}
	{
		FKLQuestStep S = Step(Mission05, LOCTEXT("Counter", "배식대에서 음식 받기"), EKLObjectiveType::Interact,
			{ Target(TEXT("FoodCounter"), LOCTEXT("CounterName", "배식대")) });
		S.CompleteMessage = LOCTEXT("GotFood", "음식을 받았습니다. 빈 테이블로 가세요.");
		Steps.Add(S);
	}
	{
		FKLQuestStep S = Step(Mission05, LOCTEXT("Eat", "테이블에서 식사하기"), EKLObjectiveType::Interact,
			{ Target(TEXT("Table"), LOCTEXT("TableName", "식당 테이블")) });
		S.bFadeOnComplete = true;
		S.CompleteMessage = LOCTEXT("Mission05Done", "MISSION 05 완료! 맛있게 먹었습니다.");
		Steps.Add(S);
	}

	// MISSION 06: first class
	{
		FKLQuestStep S = Step(Mission06, LOCTEXT("GoClass", "이공관 301호 강의실 찾아가기"), EKLObjectiveType::EnterArea,
			{ Target(TEXT("Room_301"), LOCTEXT("Room301", "이공관 301호")) });
		S.StartMessage = LOCTEXT("ClassSoon", "첫 전공 수업이 곧 시작됩니다! 시간표를 확인하고 강의실로 이동하세요.");
		Steps.Add(S);
	}
	{
		FKLQuestStep S = Step(Mission06, LOCTEXT("Sit", "빈자리에 앉기"), EKLObjectiveType::Interact,
			{ Target(TEXT("Seat_301"), LOCTEXT("SeatName", "빈자리")) });
		const FText Professor = LOCTEXT("Professor", "교수님");
		S.Dialogue.Add(Line(LOCTEXT("Class1", "자, 오늘 첫 수업은 여기까지입니다. 다들 수고했어요."), Professor));
		S.Dialogue.Add(Line(LOCTEXT("Class2", "다음 시간에 봅시다!"), Professor));
		S.bFadeOnComplete = true;
		S.CompleteMessage = LOCTEXT("Mission06Done", "MISSION 06 완료! 첫 전공 수업을 마쳤습니다.");
		Steps.Add(S);
	}

	// MISSION 07: back to the gate
	{
		FKLQuestStep S = Step(Mission07, LOCTEXT("GoGate", "학교 정문으로 돌아가기"), EKLObjectiveType::EnterArea,
			{ Target(TEXT("Gate_Exit"), LOCTEXT("Gate", "학교 정문")) });
		S.StartMessage = LOCTEXT("GoGateMessage", "첫 수업까지 무사히 마쳤습니다! 이제 학교 정문으로 돌아가 오늘 하루를 마무리하세요.");
		S.bEndsGame = true;
		Steps.Add(S);
	}

	Timetable.Reset();
	{
		FKLTimetableEntry Entry;
		Entry.Day = LOCTEXT("Monday", "MON");
		Entry.Time = LOCTEXT("ClassTime", "13:00 - 14:50");
		Entry.Course = LOCTEXT("Course", "프로그래밍 기초");
		Entry.Room = LOCTEXT("Room", "이공관 301호");
		Timetable.Add(Entry);
	}

	// TODO: placeholder menu until the design team decides
	FoodMenu = {
		LOCTEXT("Food1", "제육덮밥"),
		LOCTEXT("Food2", "돈까스"),
		LOCTEXT("Food3", "김치찌개"),
		LOCTEXT("Food4", "비빔밥")
	};

	ClearSummary = {
		LOCTEXT("Summary1", "학생증 발급"),
		LOCTEXT("Summary2", "캠퍼스 탐방"),
		LOCTEXT("Summary3", "전공책 대출"),
		LOCTEXT("Summary4", "첫 점심 식사"),
		LOCTEXT("Summary5", "첫 전공 수업")
	};
}

UKLGameData* UKLGameData::CreateDefault(UObject* Outer)
{
	UKLGameData* Data = NewObject<UKLGameData>(Outer, NAME_None, RF_Transient);
	Data->ResetToDefaults();
	return Data;
}

#undef LOCTEXT_NAMESPACE
