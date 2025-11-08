#include <iostream>
#include <thread>
#include <semaphore> // C++20 헤더
#include <vector>
#include <chrono>
#include <windows.h>// Windows API 헤더
#include <tchar.h>

///////////////////////////////////////////////////////////////
// 세마포어 기본 예제
///////////////////////////////////////////////////////////////

// 세마포어 (최대 카운트 = 2)
std::counting_semaphore sem(2);

void Semaphore_Task(int id) {
    sem.acquire(); // 카운트 1 감소 (0이면 대기)

    // --- (시작) 임계 영역 ---
    // 이 영역은 동시에 최대 2개의 스레드가 실행합니다.
    std::cout << "[Sem] 스레드 " << id << " 작업 중..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::cout << "[Sem] 스레드 " << id << " 작업 완료." << std::endl;
    // --- (종료) 임계 영역 ---

    sem.release(); // 카운트 1 증가 (대기 중인 스레드 깨움)
}

void semaphore_basic() {
    std::vector<std::thread> threads;
    std::cout << "--- 세마포어 테스트 (N=2) ---" << std::endl;
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back(Semaphore_Task, i + 1);
    }
    for (auto& t : threads) {
        t.join();
    }
}

///////////////////////////////////////////////////////////////
// 세마포어 신호 예제
///////////////////////////////////////////////////////////////

std::binary_semaphore bsem(0);

void Task_A() { // 생산자 (신호를 보내는 쪽)
    std::cout << "[A] 데이터 준비 중... (3초 소요)" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "[A] 준비 완료! '이제 해도 돼!'라고 신호 전송." << std::endl;

    // B가 acquire()할 수 있도록 카운트를 1 올립니다.
    bsem.release();
}

void Task_B() { // 소비자 (신호를 받는 쪽)
    std::cout << "[B] A가 신호를 줄 때까지 대기 중..." << std::endl;

    // 카운트가 0이므로 A가 release() 해줄 때까지 여기서 영원히 대기
    bsem.acquire();

    std::cout << "[B] 신호 받음! 작업 시작." << std::endl;
}

void semaphore_signal() {
    std::cout << std::endl;
    std::cout << "--- 세마포어 신호 테스트 ---" << std::endl;
    std::thread tA(Task_A);
    std::thread tB(Task_B);
    tA.join();
    tB.join();
}


///////////////////////////////////////////////////////////////
// Windows API 세마포어 예제 ( 프로세스 간 동기화 )
///////////////////////////////////////////////////////////////

// 1. 모든 프로세스가 공유할 세마포어의 고유 이름
const TCHAR* SEMAPHORE_NAME = _T("MyInterProcessSemaphore_67890");

// 2. 동시에 허용할 최대 개수 (N=2)
const int MAX_COUNT = 2;

void semaphore_winAPI() {
    HANDLE hSemaphore;

    std::cout << "세마포어를 생성하거나 엽니다 (최대 " << MAX_COUNT << "개)" << std::endl;

    // 3. 세마포어 생성 (또는 열기)
    // 이 이름(SEMAPHORE_NAME)으로 시스템에 Semaphore 객체를 생성합니다.
    hSemaphore = CreateSemaphore(
        NULL,           // 기본 보안 속성
        MAX_COUNT,      // (중요) 초기 카운트
        MAX_COUNT,      // (중요) 최대 카운트
        SEMAPHORE_NAME  // 세마포어의 고유 이름
    );

    if (hSemaphore == NULL) {
        std::cerr << "CreateSemaphore 에러: " << GetLastError() << std::endl;
        return;
    }
    else if (GetLastError() == ERROR_ALREADY_EXISTS) {
        std::cout << "이미 존재하는 세마포어에 연결되었습니다." << std::endl;
    }
    else {
        std::cout << "새 세마포어를 생성했습니다." << std::endl;
    }

    // --- 임계 영역 시뮬레이션 ---
    std::cout << "리소스(라이선스) 획득을 시도합니다..." << std::endl;

    // 4. 리소스 획득 (acquire)
    // 세마포어 카운트가 1이상이 될때까지 무한정 대기합니다.
    // 획득에 성공하면 카운트가 1 감소합니다.
    DWORD dwWaitResult = WaitForSingleObject(
        hSemaphore, // 대기할 세마포어 핸들
        INFINITE    // 무한정 대기
    );

    if (dwWaitResult == WAIT_OBJECT_0) {
        // --- (시작) 임계 영역 ---
        // 이 블록은 시스템 전체에서 동시에 최대 MAX_COUNT(2)개만 실행됩니다.
        std::cout << "\n=== 리소스 획득 (성공) ===" << std::endl;
        std::cout << "공유 자원을 5초간 사용합니다..." << std::endl;

        Sleep(5000); // 5초간 작업 시뮬레이션

        std::cout << "공유 자원 사용 완료." << std::endl;
        std::cout << "=== 리소스 반납 ===\n" << std::endl;
        // --- (종료) 임계 영역 ---

        // 5. 리소스 반납 (release)
        // 카운트를 1 증가시켜 대기 중인 다른 프로세스가 
        // 획득(acquire)할 수 있도록 합니다.
        if (!ReleaseSemaphore(
            hSemaphore, // 반납할 세마포어 핸들
            1,          // 반납할 카운트 (1개)
            NULL        // 이전 카운트를 받아올 변수 (필요 없음)
        )) {
            std::cerr << "ReleaseSemaphore 에러: " << GetLastError() << std::endl;
        }
    }
    else {
        // 대기 중 에러 발생
        std::cerr << "WaitForSingleObject 에러: " << GetLastError() << std::endl;
    }

    // 6. 핸들 닫기
    CloseHandle(hSemaphore);

    std::cout << "프로그램이 종료됩니다..." << std::endl;
    Sleep(1000);
}

///////////////////////////////////////////////////////////////
// main 함수
///////////////////////////////////////////////////////////////


int main() {
	semaphore_basic();
	semaphore_signal();
	semaphore_winAPI();

    return 0;
}