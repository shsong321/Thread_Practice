#include <iostream>
#include <thread>
#include <vector>
#include <atomic> // std::atomic 헤더

///////////////////////////////////////////////////////////////
// 원자적 연산 카운터 예제
///////////////////////////////////////////////////////////////

// 1. "Bad": 일반 정수 (Race Condition 발생)
int g_normal_counter = 0;

// 2. "Good": 원자적 정수
std::atomic<int> g_atomic_counter = 0;

// 일반 정수를 증가시키는 함수
void task_normal() {
    for (int i = 0; i < 100000; ++i) {
        g_normal_counter++; // <-- 여기서 경쟁 상태 발생!
    }
}

// 원자적 정수를 증가시키는 함수
void task_atomic() {
    for (int i = 0; i < 100000; ++i) {
        g_atomic_counter++; // <-- 원자적으로 1 증가 (안전함)
        // (내부적으로는 g_atomic_counter.fetch_add(1);과 유사)
    }
}

void atomicOperation_counter() {
    std::vector<std::thread> threads;
    const int num_threads = 10;

    // --- 1. 일반 정수 테스트 ---
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(task_normal);
    }
    for (auto& t : threads) {
        t.join();
    }
    // 100만(10 * 10만)이 나와야 하지만, 훨씬 적은 수가 나옴
    std::cout << "[Normal]   Expected: " << 100000 * num_threads << std::endl;
    std::cout << "[Normal]   Result:   " << g_normal_counter << std::endl;

    threads.clear();

    // --- 2. 원자적 정수 테스트 ---
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(task_atomic);
    }
    for (auto& t : threads) {
        t.join();
    }
    // std::atomic을 사용하면 항상 정확한 100만 값이 나옴
    std::cout << "[Atomic]   Expected: " << 100000 * num_threads << std::endl;
    std::cout << "[Atomic]   Result:   " << g_atomic_counter << std::endl; // 1000000

    return;
}

///////////////////////////////////////////////////////////////
// 원자적 연산 구조체
///////////////////////////////////////////////////////////////

#include <iostream>
#include <atomic>   // std::atomic 헤더
#include <thread>   // std::thread 헤더
#include <chrono>   // std::this_thread::sleep_for

// 1. C++ 표준에 따라 '단순 복사 가능(Trivially Copyable)'한 구조체
//    (사용자 정의 소멸자, 복사 생성자, 가상 함수 등이 없음)
struct Config {
    int version;
    bool isEnabled;
};

// 2. struct 'Config' 전체를 원자적으로 감쌉니다.
//    (Config 객체 전체가 '한 덩어리'로 읽고 쓰여집니다)
std::atomic<Config> g_atomic_config = { {1, false} }; // 초기값 설정

// [Writer 스레드] 2초 뒤에 Config를 '전체' 덮어씁니다.
void writer_thread() {
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::cout << "[Writer] 2초 뒤에 Config를 버전 2로 업데이트합니다..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // 3. store (쓰기): 새 Config 객체를 만듭니다.
    Config new_config = { 2, true };

    // g_atomic_config에 new_config의 내용을 '원자적으로' 덮어씁니다.
    g_atomic_config.store(new_config);

    std::cout << "[Writer] Config 업데이트 완료!" << std::endl;
}

// [Reader 스레드] 0.5초마다 Config를 확인합니다.
void reader_thread() {
    Config current_config;

    for (int i = 0; i < 10; ++i) {

        // 4. load (읽기): 현재 g_atomic_config의 값을 '원자적으로' 읽어옵니다.
        //    (읽는 도중 Writer가 값을 덮어쓰려 해도,
        //     '이전 값' 또는 '완전히 새로운 값' 둘 중 하나만 읽게 보장됩니다.)
        current_config = g_atomic_config.load();

        std::cout << "[Reader] 현재 Config: 버전=" << current_config.version
            << ", 활성화=" << (current_config.isEnabled ? "true" : "false")
            << std::endl;

        if (current_config.version == 2) {
            std::cout << "[Reader] !! 버전 2 업데이트 감지 !! " << std::endl;
            break; // 루프 종료
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

void atomicOperation_struct() {
    std::cout << "--- atomic<struct> 간단한 예제 (load/store) ---" << std::endl;

    // Reader 스레드가 먼저 시작해서 '대기'하는 모습을 보여줍니다.
    std::thread reader(reader_thread);
    std::thread writer(writer_thread);

    reader.join();
    writer.join();

    return;
}

///////////////////////////////////////////////////////////////
// main 함수
///////////////////////////////////////////////////////////////
int main() {
    //atomicOperation_counter();
	atomicOperation_struct();
    return 0;
}