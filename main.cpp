#include <iostream>
#include "Reflection.h"

// 예제 클래스 정의
struct Name
{
	std::string first;
	std::string last;
};

struct Person
{
	Name name;
	int age;
	float height;
	uint32_t id;  // 메타데이터에 포함하지 않음
};

BEGIN_META_CLASS(Name)
	META_FIELD(first)
	META_FIELD(last)
END_META_CLASS()

BEGIN_META_CLASS(Person)
	META_FIELD(name)
	META_FIELD(age)
	META_FIELD(height)
END_META_CLASS()

int main()
{
	// 원본 객체 생성
	Person original;
	original.name = { "Izuna", "Kuda" };
	original.age = 15;
	original.height = 155.0f; 
	original.id = 123456; // 메타데이터에 포함되지 않음

	// 메타 데이터 가져오기
	MetaClass metaClass = GetMetaClass<Person>();

	// 메타 데이터를 이용해 복사 생성
	Person* copy = CreateInstanceFromMetaSafe<Person>(metaClass, &original);

	// 결과 출력
	std::cout << "[ Original: " << original.id <<" ] ->  " << original.name.last << " " << original.name.first << ", " << original.age << ", " << original.height << std::endl;
	std::cout << "[ Copy: " << copy->id << " ] ->  " << copy->name.last << " " << copy->name.first << ", " << copy->age << ", " << original.height << std::endl;

	delete copy;

	return 0;
}