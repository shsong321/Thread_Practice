// ConsoleApplication.cpp : 이 파일에는 'main' 함수가 포함됩니다. 거기서 프로그램 실행이 시작되고 종료됩니다.
//

#include <iostream>

using namespace std;

class Gun {
private:
	int bulletCnt;
public:
	Gun(int bCnt) : bulletCnt(bCnt) {}
	void SetBullet(int bCnt) {
		bulletCnt = bCnt;
	}
	void shoot() {
		if (bulletCnt > 0) {
			bulletCnt--;
			cout << "빵!" << endl;
		}
		else {
			cout << "총알 없음" << endl;
		}
	}
};

class Police {
private:
	Gun* gun;
public:
	Police() {
		gun = new Gun(0);
	}
	~Police() {
		delete gun;
	}
	void fire() {
		gun->shoot();
	}
	// 장전
	void reload(int bCnt) {
		gun->SetBullet(bCnt);
	}

};



int main()
{
	Police p;
	p.fire(); // 총알 없음
	p.reload(3); // 장전
	p.fire(); // 빵!
	p.fire(); // 빵!
	p.fire(); // 빵!
	p.fire(); // 총알 없음
	return 0;
}

