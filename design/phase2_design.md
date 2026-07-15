# Phase 2 Design — 데이터 생성 엔진 확장

## 배경

현재 지원 타입은 `int`, `float`, `bool`, `string` 4종이며 `kSupportedFieldTypes`(`src/Config.hpp`)에 정의되어 있다. PRD 7(향후 고려사항)은 enum/선택형, 날짜 등의 확장을 언급한다. PoC 단계에서 실사용 시나리오에 자주 등장하는 두 가지, `enum`(선택형 값 목록)과 `date`(날짜 범위)를 우선 추가한다.

## 목표

- `enum` 타입: `values` 배열 중 하나를 무작위로 선택.
- `date` 타입: `min`/`max` 날짜(문자열, `YYYY-MM-DD`) 범위 내 무작위 날짜를 문자열로 생성.
- 신규 타입 추가가 Phase 1에서 마련한 단일 출처(`kSupportedFieldTypes`) 구조를 따르도록 확장한다.

## 변경 사항

### 1. `FieldSpec` 확장 (`src/Config.hpp`)

- `std::vector<std::string> values;` 추가 — `enum` 타입 전용.
- `min`/`max`는 기존 `double` 필드를 그대로 쓰기 애매하므로(`date`는 문자열), `date` 전용으로 `std::string minDate;`, `std::string maxDate;` 필드를 추가한다.
- `kSupportedFieldTypes`에 `"enum"`, `"date"` 추가 (배열 크기 4 -> 6).

### 2. `Config::parseField` 검증 확장 (`src/Config.cpp`)

- `type == "enum"`: `values` 배열이 존재하고 비어 있지 않아야 함. 각 원소는 문자열이어야 함.
- `type == "date"`: `minDate`/`maxDate`가 `YYYY-MM-DD` 형식이며 `minDate <= maxDate`여야 함. 날짜 파싱은 `std::tm` + `strptime` 대신 `std::chrono` (C++20 `<chrono>` `year_month_day`는 컴파일러 지원이 불확실하므로) 간단한 수동 파싱(연/월/일 분리 후 `int` 검증)으로 처리해 이식성을 확보한다.

### 3. `DataGenerator::generateField` 확장 (`src/Generator.cpp`)

- `enum`: `values`에서 균등 분포로 인덱스를 뽑아 문자열 반환.
- `date`: `minDate`~`maxDate`를 "일수 차이"로 변환(간단한 날짜 → 순번 변환 함수, 윤년 고려한 하루 단위 누적 방식) 후 균등 분포로 오프셋을 뽑아 다시 날짜 문자열로 변환.
  - 날짜 계산은 외부 라이브러리 없이 표준 라이브러리만으로 구현 (Julian day number 계산 공식 사용).

### 4. 샘플 config 갱신

`config/sample_config.json`에 `enum`/`date` 필드 예시를 하나씩 추가해 문서와 실제 동작이 일치하도록 한다.

## 완료 기준

- `enum` 필드: `values` 목록 안의 값만 생성됨을 반복 실행으로 확인.
- `date` 필드: 생성된 날짜가 `minDate`~`maxDate` 범위 내에 있고 `YYYY-MM-DD` 형식임을 확인.
- 잘못된 `enum`(`values` 없음/빈 배열), 잘못된 `date`(형식 오류, `minDate > maxDate`)는 Phase 1과 동일하게 config 로드 시점에 명확한 에러로 실패.
- 기존 `int`/`float`/`bool`/`string` 동작에는 회귀가 없다.
