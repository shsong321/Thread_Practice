#include <windows.h>
#include <iostream>
#include <chrono>
#include <thread>

///////////////////////////////////////////////////////////////
// Waitable Timer 기본 예제 
///////////////////////////////////////////////////////////////

// 예제 1: 주기적인 타이머
void waitableTimer_basic() {
    std::cout << "--- 1. 주기적인 작업 테스트 (5번 반복) ---" << std::endl;
    HANDLE hTimer = NULL;
    LARGE_INTEGER liDueTime; // 윈도우에서 시간을 다루는 64비트 정수

    // 1. 타이머 생성 (자동 리셋, 이름 없음)
    hTimer = CreateWaitableTimer(NULL, FALSE, NULL);
    if (hTimer == NULL) {
        std::cerr << "CreateWaitableTimer failed: " << GetLastError() << std::endl;
        return;
    }

    std::chrono::seconds relative_time(-2);

    // 2. 타이머 설정
    // 100나노초 단위. 음수 = 현재 시간 기준 '상대 시간'
    // -20,000,000 = 2초 뒤에 처음 신호
    liDueTime.QuadPart = std::chrono::duration_cast<std::chrono::nanoseconds>(relative_time).count() / 100;

    SetWaitableTimer(
        hTimer,         // 타이머 핸들
        &liDueTime,     // 처음 신호 시간 (2초 뒤)
        1000,           // 주기 (ms) (이후 1초마다)
        NULL,           // 콜백 함수 없음
        NULL,           // 콜백 인자 없음
        0               // 절전 모드 해제 안 함
    );

    std::cout << "2초 뒤에 시작, 1초마다 5번 울립니다." << std::endl;

    for (int i = 0; i < 5; ++i) {
        // 3. 타이머가 신호 상태가 될 때까지 대기
        WaitForSingleObject(hTimer, INFINITE);
        std::cout << "타이머 신호 받음! (" << i + 1 << "/5)" << std::endl;
    }

    // 4. 정리
    CancelWaitableTimer(hTimer); // 주기적인 타이머는 취소해주는 것이 좋습니다.
    CloseHandle(hTimer);
}

///////////////////////////////////////////////////////////////
// Waitable Timer 절대 시간 예제
///////////////////////////////////////////////////////////////

// 예제 2:절대 시간 타이머
void waitableTimer_absolute() {
    std::cout << "\n--- 2. 예약된 작업 테스트 (일회성) ---" << std::endl;
    HANDLE hTimer = NULL;
    LARGE_INTEGER liDueTime;

    // 1. 타이머 생성
    hTimer = CreateWaitableTimer(NULL, FALSE, NULL);
    if (hTimer == NULL) {
        std::cerr << "CreateWaitableTimer failed: " << GetLastError() << std::endl;
        return;
    }

    // 1. 현재 UTC 시간을 FILETIME으로 바로 받음
    FILETIME ftCurrent;
    GetSystemTimeAsFileTime(&ftCurrent);

    // 2. FILETIME을 LARGE_INTEGER로 변환
    liDueTime.LowPart = ftCurrent.dwLowDateTime;
    liDueTime.HighPart = ftCurrent.dwHighDateTime;

    // 3. 100나노초 단위로 3초(3천만)를 더함
    // (음수가 아니므로 절대 시간으로 인식됨)
    std::chrono::seconds relative_time(3);
    liDueTime.QuadPart += std::chrono::duration_cast<std::chrono::nanoseconds>(relative_time).count() / 100;

    SetWaitableTimer(
        hTimer,
        &liDueTime,
        0,          // 주기 0 = 일회성
        NULL,
        NULL,
        0
	);

    std::cout << "3초 뒤에 정확히 한 번 울립니다." << std::endl;

    // 3. 대기
    WaitForSingleObject(hTimer, INFINITE);
    std::cout << "일회성 타이머 신호 받음!" << std::endl;

    // 4. 정리
    CloseHandle(hTimer);
}

///////////////////////////////////////////////////////////////
// Waitable Timer 타임아웃 예제
///////////////////////////////////////////////////////////////

// 예제 3: 타임아웃
HANDLE hWorkEvent; // '작업 완료'를 알릴 이벤트

// 3초가 걸리는 가상의 작업
void SimulateWork() {
    std::cout << "  (작업 스레드: 3초간 작업 시작...)" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "  (작업 스레드: 작업 완료! 이벤트 신호!)" << std::endl;
    SetEvent(hWorkEvent); // 작업이 끝났다고 신호를 보냄
}

void waitableTimer_timeout() {
    std::cout << "\n--- 3. 타임아웃 테스트 (5초 타임아웃 vs 3초 작업) ---" << std::endl;

    HANDLE hTimer = NULL;
    LARGE_INTEGER liDueTime;

    // 1. '작업 완료'를 알릴 이벤트 생성
    hWorkEvent = CreateEvent(NULL, TRUE, FALSE, NULL); // 수동 리셋, 비신호 상태

    // 2. '5초 타임아웃'을 알릴 타이머 생성 및 설정
    hTimer = CreateWaitableTimer(NULL, FALSE, NULL);
    std::chrono::seconds relative_time(5);
    liDueTime.QuadPart = -std::chrono::duration_cast<std::chrono::nanoseconds>(relative_time).count() / 100; // 5초 뒤
    SetWaitableTimer(hTimer, &liDueTime, 0, NULL, NULL, 0);

    // 3. 대기할 객체 2개를 배열로 준비
    HANDLE hObjects[2];
    hObjects[0] = hWorkEvent; // 0번 인덱스: 작업 완료
    hObjects[1] = hTimer;     // 1번 인덱스: 타임아웃

    // 4. 작업 스레드 시작
    std::thread workThread(SimulateWork);

    std::cout << "[메인 스레드] '작업 완료' 또는 '5초 타임아웃' 중 먼저 오는 것을 기다립니다..." << std::endl;

    // 5. [핵심] 여러 객체를 동시에 대기
    DWORD dwResult = WaitForMultipleObjects(
        2,        // 2개의 객체
        hObjects, // [작업, 타이머]
        FALSE,    // 둘 중 '하나'만 신호가 와도 리턴
        INFINITE  // 무한정 대기
    );

    // 6. 결과 확인
    if (dwResult == WAIT_OBJECT_0 + 0) { // 0번 객체(hWorkEvent)가 신호
        std::cout << "[메인 스레드] 5초 안에 작업이 완료되었습니다. (성공)" << std::endl;
    }
    else if (dwResult == WAIT_OBJECT_0 + 1) { // 1번 객체(hTimer)가 신호
        std::cout << "[메인 스레드] 5초가 지났습니다. (타임아웃)" << std::endl;
    }

    // 7. 정리
    workThread.join();
    CloseHandle(hWorkEvent);
    CloseHandle(hTimer);
}



///////////////////////////////////////////////////////////////
// main 함수
///////////////////////////////////////////////////////////////

int main() {
    //waitableTimer_basic();
	//waitableTimer_absolute();
    waitableTimer_timeout();

    return 0;
}