using System;
using System.Collections.Generic;
using System.Threading; // Thread, Semaphore, SemaphoreSlim 클래스용

public class Program
{
    ///////////////////////////////////////////////////////////////
    // 세마포어 기본 예제 (C++ std::counting_semaphore 대응)
    ///////////////////////////////////////////////////////////////

    // C++의 std::counting_semaphore(2)와 동일합니다.
    // 초기 카운트 2, 최대 카운트 2
    private static SemaphoreSlim basicSem = new SemaphoreSlim(2, 2);

    private static void Semaphore_Task(int id)
    {
        // C++의 sem.acquire()와 동일합니다.
        basicSem.Wait();

        try
        {
            // --- (시작) 임계 영역 ---
            // 이 영역은 동시에 최대 2개의 스레드가 실행합니다.
            Console.WriteLine($"[Sem] 스레드 {id} 작업 중...");
            Thread.Sleep(1000); // 1초 대기
            Console.WriteLine($"[Sem] 스레드 {id} 작업 완료.");
            // --- (종료) 임계 영역 ---
        }
        finally
        {
            // C++의 sem.release()와 동일합니다.
            // try-finally를 사용해 작업 중 예외가 발생해도 
            // 세마포어가 반드시 해제되도록 보장합니다.
            basicSem.Release();
        }
    }

    public static void SemaphoreBasic()
    {
        List<Thread> threads = new List<Thread>();
        Console.WriteLine("--- 세마포어 테스트 (N=2) ---");
        for (int i = 0; i < 5; i++)
        {
            // C# 스레드에 파라미터를 넘길 때
            // 루프 변수(i)를 로컬 변수(id)에 복사해야 합니다. (클로저 문제)
            int id = i + 1;
            Thread t = new Thread(() => Semaphore_Task(id));
            threads.Add(t);
            t.Start();
        }

        foreach (var t in threads)
        {
            t.Join();
        }
    }

    ///////////////////////////////////////////////////////////////
    // 세마포어 신호 예제 (C++ std::binary_semaphore 대응)
    ///////////////////////////////////////////////////////////////

    // C++의 std::binary_semaphore(0)와 동일합니다.
    // 초기 카운트 0, 최대 카운트 1
    private static SemaphoreSlim signalSem = new SemaphoreSlim(0, 1);

    private static void Task_A()
    { // 생산자 (신호를 보내는 쪽)
        Console.WriteLine("[A] 데이터 준비 중... (3초 소요)");
        Thread.Sleep(3000);
        Console.WriteLine("[A] 준비 완료! '이제 해도 돼!'라고 신호 전송.");

        // B가 Wait()에서 깨어날 수 있도록 카운트를 1 올립니다.
        signalSem.Release();
    }

    private static void Task_B()
    { // 소비자 (신호를 받는 쪽)
        Console.WriteLine("[B] A가 신호를 줄 때까지 대기 중...");

        // 카운트가 0이므로 A가 Release() 해줄 때까지 여기서 영원히 대기
        signalSem.Wait();

        Console.WriteLine("[B] 신호 받음! 작업 시작.");
    }

    public static void SemaphoreSignal()
    {
        Console.WriteLine();
        Console.WriteLine("--- 세마포어 신호 테스트 ---");
        Thread tA = new Thread(Task_A);
        Thread tB = new Thread(Task_B);

        // 두 스레드 시작
        tA.Start();
        tB.Start();

        // 두 스레드 종료 대기
        tA.Join();
        tB.Join();
    }

    ///////////////////////////////////////////////////////////////
    // Windows API 세마포어 예제 ( 프로세스 간 동기화 )
    ///////////////////////////////////////////////////////////////

    // 1. 모든 프로세스가 공유할 세마포어의 고유 이름
    private const string SEMAPHORE_NAME = "MyInterProcessSemaphore_67890";
    // 2. 동시에 허용할 최대 개수 (N=2)
    private const int MAX_COUNT = 2;

    public static void SemaphoreWinApi()
    {
        Console.WriteLine();
        Console.WriteLine("--- Windows API 세마포어 테스트 (프로세스 간 동기화) ---");
        Console.WriteLine($"세마포어를 생성하거나 엽니다 (최대 {MAX_COUNT}개)");

        Semaphore hSemaphore = null;

        try
        {
            // 3. 세마포어 생성 (또는 열기)
            // C#의 Semaphore 클래스가 C++의 CreateSemaphore API를 래핑합니다.
            hSemaphore = new Semaphore(
                MAX_COUNT,        // (중요) 초기 카운트
                MAX_COUNT,        // (중요) 최대 카운트
                SEMAPHORE_NAME,   // 세마포어의 고유 이름
                out bool createdNew // C++의 GetLastError() == ERROR_ALREADY_EXISTS와 동일
            );

            if (createdNew)
            {
                Console.WriteLine("새 세마포어를 생성했습니다.");
            }
            else
            {
                Console.WriteLine("이미 존재하는 세마포어에 연결되었습니다.");
            }

            Console.WriteLine("리소스(라이선스) 획득을 시도합니다...");

            // 4. 리소스 획득 (acquire)
            // C++의 WaitForSingleObject(INFINITE)와 동일합니다.
            hSemaphore.WaitOne();

            // --- (시작) 임계 영역 ---
            try
            {
                Console.WriteLine("\n=== 리소스 획득 (성공) ===");
                Console.WriteLine("공유 자원을 5초간 사용합니다...");
                Thread.Sleep(5000); // 5초간 작업 시뮬레이션
                Console.WriteLine("공유 자원 사용 완료.");
                Console.WriteLine("=== 리소스 반납 ===\n");
            }
            finally
            {
                // 5. 리소스 반납 (release)
                // C++의 ReleaseSemaphore(h, 1, NULL)와 동일합니다.
                hSemaphore.Release(1);
            }
            // --- (종료) 임계 영역 ---
        }
        catch (Exception ex)
        {
            // (예: 권한 문제로 세마포어 생성 실패 시 등)
            Console.Error.WriteLine($"세마포어 에러: {ex.Message}");
        }
        finally
        {
            // 6. 핸들 닫기
            // C++의 CloseHandle()과 동일합니다.
            hSemaphore?.Dispose();
        }

        Console.WriteLine("프로그램이 종료됩니다...");
        Thread.Sleep(1000);
    }


    ///////////////////////////////////////////////////////////////
    // main 함수
    ///////////////////////////////////////////////////////////////

    public static void Main(string[] args)
    {
        // C++ main 함수와 동일하게 3개의 예제를 순차적으로 실행
        SemaphoreBasic();
        SemaphoreSignal();
        SemaphoreWinApi();
    }
}