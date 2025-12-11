#pragma once
#include <vector>
#include <string>
#include <functional>

// 메타 데이터를 이용한 복사 생성이 목적입니다.
// 단순히 멤버 변수의 이름과 오프셋, 크기,
// 그리고 타입 이름을 저장하는 구조체입니다.

// 필드 복사 함수 타입
using CopyFunction = std::function<void(void*, const void*)>;

struct MetaField
{
	const char* name;
	size_t offset;
	size_t size;
	CopyFunction copyFunc;
};

struct MetaClass
{
	const char* className;
	std::vector<MetaField> fields;
	//생성자
};

template<typename T>
void CopyField(void* dest, const void* src)
{
	// placement new를 사용해 복사 생성
	new (dest) T(*reinterpret_cast<const T*>(src));
}

// POD 타입용 memcpy 복사
template<typename T>
typename std::enable_if<std::is_trivially_copyable<T>::value, void>::type
CopyFieldPOD(void* dest, const void* src)
{
	memcpy(dest, src, sizeof(T));
}

// 매크로 정의
#define BEGIN_META_CLASS(klassName) \
	template<> \
	struct MetaClassProvider<klassName> { \
		using ThisClass = klassName; \
		static MetaClass GetMetaClass() { \
			MetaClass metaClass; \
			metaClass.className = u8#klassName;

#define META_FIELD(fieldName) \
	metaClass.fields.push_back(MetaField{ \
		u8#fieldName, \
		offsetof(ThisClass, fieldName), \
		sizeof(((ThisClass*)0)->fieldName), \
		[](void* dest, const void* src) { \
			using FieldType = decltype(ThisClass::fieldName); \
			new (dest) FieldType(*reinterpret_cast<const FieldType*>(src)); \
		} \
	});

#define END_META_CLASS() \
			return metaClass; \
		} \
	};

template<typename T>
struct MetaClassProvider;

template<typename T>
MetaClass GetMetaClass()
{
	return MetaClassProvider<T>::GetMetaClass();
}

// 메타 데이터를 이용한 복사 생성 함수
template<typename T>
T* CreateInstanceFromMeta(const MetaClass& metaClass, const void* source)
{
	// 기본 생성자로 객체 생성
	T* instance = new T();

	// 각 필드를 개별적으로 복사
	for (const auto& field : metaClass.fields)
	{
		void* destFieldPtr = (char*)instance + field.offset;
		const void* srcFieldPtr = (const char*)source + field.offset;

		// 먼저 기존 객체 소멸 (기본 생성자로 이미 생성된 상태)
		// 이후 placement new로 복사 생성
		// 주의: 이 방법은 간단하지만 완벽하지 않음

		// 복사 함수 사용
		if (field.copyFunc)
		{
			// 기존 객체를 명시적으로 소멸시키고 복사 생성
			// std::string 등의 경우 이미 초기화되어 있으므로 대입 연산자 사용이 안전
			field.copyFunc(destFieldPtr, srcFieldPtr);
		}
	}

	return instance;
}

// 더 나은 복사 생성 함수 (placement new 사용)
template<typename T>
T* CreateInstanceFromMetaSafe(const MetaClass& metaClass, const void* source)
{
	// 메모리만 할당 (생성자 호출 안 함)
	void* memory = ::operator new(sizeof(T));

	// 각 필드를 placement new로 복사 생성
	for (const auto& field : metaClass.fields)
	{
		void* destFieldPtr = (char*)memory + field.offset;
		const void* srcFieldPtr = (const char*)source + field.offset;

		if (field.copyFunc)
		{
			field.copyFunc(destFieldPtr, srcFieldPtr);
		}
	}

	return reinterpret_cast<T*>(memory);
}