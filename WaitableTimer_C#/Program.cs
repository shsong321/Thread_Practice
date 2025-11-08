using System;
using System.Threading;

public class Program
{
    ///////////////////////////////////////////////////////////////
    // Waitable Timer 기본 예제 (C#에서는 System.Threading.Timer)
    ///////////////////////////////////////////////////////////////

    // C++의 for 루프 카운터를 흉내 내기 위한 변수
    private static int periodicCounter = 0;
    // C++의 WaitForSingleObject를 흉내 내기 위해, 
    // 메인 스레드가 5번의 신호를 기다리도록 하는 이벤트
    private static ManualResetEvent periodicDoneEvent = new ManualResetEvent(false);

    // C# 타이머는 콜백 함수를 실행합니다.
    private static void PeriodicTimer_Callback(object state)
    {
        periodicCounter++;
        Console.WriteLine($"타이머 신호 받음! ({periodicCounter}/5)");

        if (periodicCounter >= 5)
        {
            // 5번 모두 실행했으면 메인 스레드를 깨웁니다.
            periodicDoneEvent.Set();
        }
    }

    // 예제 1: 주기적인 타이머
    public static void WaitableTimerBasic()
    {
        Console.WriteLine("--- 1. 주기적인 작업 테스트 (5번 반복) ---");

        // C#의 System.Threading.Timer
        // 1. C++의 CreateWaitableTimer + SetWaitableTimer
        Timer hTimer = new Timer(
            PeriodicTimer_Callback, // 타이머가 울릴 때마다 실행할 콜백
            null,                   // 콜백에 전달할 상태 (없음)
            2000,                   // 2초 뒤에 처음 시작 (DueTime)
            1000                    // 1초마다 반복 (Period)
        );

        Console.WriteLine("2초 뒤에 시작, 1초마다 5번 울립니다.");

        // 2. C++의 WaitForSingleObject(hTimer, INFINITE) 루프 대신
        //    메인 스레드는 5번의 작업이 완료되기를 기다립니다.
        periodicDoneEvent.WaitOne();

        // 3. 정리 (C++의 CancelWaitableTimer / CloseHandle)
        hTimer.Dispose();
        periodicDoneEvent.Dispose();
    }

    ///////////////////////////////////////////////////////////////
    // Waitable Timer 절대 시간 예제
    ///////////////////////////////////////////////////////////////

    // C++의 WaitForSingleObject를 흉내 내기 위한 이벤트
    private static AutoResetEvent absoluteTimerEvent = new AutoResetEvent(false);

    // C# 타이머의 콜백
    private static void AbsoluteTimer_Callback(object state)
    {
        // 메인 스레드(WaitOne)를 깨웁니다.
        absoluteTimerEvent.Set();
    }

    // 예제 2: 절대 시간 타이머 (C++ 방식 대응)
    public static void WaitableTimerAbsolute()
    {
        Console.WriteLine("\n--- 2. 예약된 작업 테스트 (절대 시간) ---");

        // 1. [C++의 GetSystemTimeAsFileTime + 3초]
        //    C#에서는 DateTime.UtcNow.AddSeconds(3)를 사용해
        //    목표가 되는 '절대 시간'을 먼저 계산합니다.
        DateTime targetTimeUtc = DateTime.UtcNow.AddSeconds(3);

        // (디버깅용 출력)
        Console.WriteLine($"[Debug] 현재 UTC: {DateTime.UtcNow:HH:mm:ss.fff}");
        Console.WriteLine($"[Debug] 타겟 UTC: {targetTimeUtc:HH:mm:ss.fff}");

        // 2. [C++의 SetWaitableTimer(&liDueTime)]
        //    C#의 Timer는 절대 시간을 받지 못하므로,
        //    "목표 시간(절대) - 현재 시간(절대) = 남은 시간(상대)"을 계산합니다.
        TimeSpan dueTime = targetTimeUtc - DateTime.UtcNow;

        // (엣지 케이스: 계산 도중 3초가 이미 지났다면 즉시 실행)
        if (dueTime < TimeSpan.Zero)
        {
            dueTime = TimeSpan.Zero;
        }

        // 3. 계산된 '남은 시간(dueTime)'을 타이머에 설정합니다.
        Timer hTimer = new Timer(
            AbsoluteTimer_Callback,   // 콜백
            null,                     // 상태
            dueTime,                  // 계산된 상대 시간
            Timeout.InfiniteTimeSpan  // 주기 0 = 일회성
        );

        Console.WriteLine($"3초 뒤 ({targetTimeUtc:HH:mm:ss} UTC)에 정확히 한 번 울립니다.");

        // 4. 대기 (C++의 WaitForSingleObject)
        absoluteTimerEvent.WaitOne();
        Console.WriteLine("일회성 타이머 신호 받음!");

        // 5. 정리
        hTimer.Dispose();
        absoluteTimerEvent.Dispose();
    }

    ///////////////////////////////////////////////////////////////
    // Waitable Timer 타임아웃 예제
    ///////////////////////////////////////////////////////////////

    // 예제 3: 타임아웃
    // C++의 hWorkEvent (CreateEvent(..., TRUE, ...))
    private static ManualResetEvent hWorkEvent = new ManualResetEvent(false);

    // C++의 SimulateWork
    private static void SimulateWork()
    {
        Console.WriteLine("  (작업 스레드: 3초간 작업 시작...)");
        Thread.Sleep(3000); // 3초 대기
        Console.WriteLine("  (작업 스레드: 작업 완료! 이벤트 신호!)");
        hWorkEvent.Set(); // C++의 SetEvent
    }

    public static void WaitableTimerTimeout()
    {
        Console.WriteLine("\n--- 3. 타임아웃 테스트 (5초 타임아웃 vs 3초 작업) ---");

        // C#에서는 WaitableTimer 객체를 따로 만들지 않습니다.
        // WaitAny 함수의 'timeout' 파라미터가 그 역할을 대신합니다.

        // 1. C++의 hWorkEvent
        WaitHandle[] hObjects = { hWorkEvent };

        // 2. 작업 스레드 시작
        Thread workThread = new Thread(SimulateWork);
        workThread.Start();

        Console.WriteLine("[메인 스레드] '작업 완료' 또는 '5초 타임아웃' 중 먼저 오는 것을 기다립니다...");

        // 3. [핵심] 여러 객체를 동시에 대기
        // C++의 WaitForMultipleObjects
        int index = WaitHandle.WaitAny(
            hObjects, // [작업 완료 이벤트]
            5000      // [5초 타임아웃] (C++의 hTimer 역할)
        );

        // 4. 결과 확인
        if (index == 0) // 0번 객체(hWorkEvent)가 신호
        {
            // C++의 (dwResult == WAIT_OBJECT_0 + 0)
            Console.WriteLine("[메인 스레드] 5초 안에 작업이 완료되었습니다. (성공)");
        }
        else if (index == WaitHandle.WaitTimeout) // 타임아웃 상수
        {
            // C++의 (dwResult == WAIT_OBJECT_0 + 1) -> 타이머가 신호
            Console.WriteLine("[메인 스레드] 5초가 지났습니다. (타임아웃)");
        }

        // 5. 정리
        workThread.Join();
        hWorkEvent.Dispose();
    }

    ///////////////////////////////////////////////////////////////
    // main 함수
    ///////////////////////////////////////////////////////////////
    public static void Main(string[] args)
    {
        //WaitableTimerBasic();
        WaitableTimerAbsolute();
        //WaitableTimerTimeout();
    }
}