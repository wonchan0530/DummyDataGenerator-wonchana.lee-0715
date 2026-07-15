# Phase 5 Design — 테스트 체계 구축

## 배경

지금까지 Phase 1~4의 "완료 기준"은 모두 수동으로 확인해 왔다 (코드 리뷰 수준의 자체 검토). CLAUDE.md에도 "테스트 프레임워크 미정"으로 남아 있다. PoC 단계이므로 무거운 외부 테스트 프레임워크(GoogleTest/Catch2) 도입은 과하다고 판단, **CTest + 직접 작성한 assert 기반 테스트 실행 파일**로 최소 구성한다. 이렇게 하면 외부 의존성 추가 없이(=오프라인 빌드 리스크 없이) `ctest` 한 번으로 전체 테스트를 돌릴 수 있다.

## 목표

- 단위 테스트: `Config` 파싱/검증, `DataGenerator` 생성 규칙.
- E2E 테스트: 실제 빌드된 `dummy_data_generator` 바이너리를 샘플 config로 실행하고 결과를 검사.
- `ctest`로 전체 실행, 실패 시 표준 CTest 방식으로 어떤 테스트가 실패했는지 보고.

## 테스트 구성

### 1. 경량 assert 유틸

`tests/TestUtil.hpp` (헤더 온리): `CHECK(cond, message)` 매크로 — 실패 시 `std::cerr`에 메시지 출력 후 `std::exit(1)`. 각 테스트 실행 파일은 `main()`에서 여러 케이스를 순서대로 호출하고, 끝까지 도달하면 0을 반환한다 (CTest는 종료 코드로 pass/fail 판정).

### 2. `tests/test_config.cpp`

- 정상 config 파싱 성공 케이스 (Phase 1~2에서 추가된 필드 포함: enum, date).
- 실패 케이스들이 실제로 예외를 던지는지 (`try/catch`로 감싸고 예외가 안 던져지면 실패 처리):
  - `count` 음수
  - 미지원 `type`
  - numeric 필드 `min > max`
  - `string` 필드 `length < 0`
  - `enum` 필드 `values` 빈 배열
  - `date` 필드 형식 오류 / `minDate > maxDate`
  - 필수 키(`output`/`count`/`fields`) 누락
- 각 케이스는 임시 JSON 문자열을 임시 파일로 써서 `Config::loadFromFile`에 통과시킨다 (표준 라이브러리만 사용, 별도 mocking 없음).

### 3. `tests/test_generator.cpp`

- 동일 seed로 두 번 생성 시 완전히 동일한 데이터셋이 나오는지 (재현성, PRD 4의 사용자 스토리 대응).
- 각 타입별 값이 선언된 범위/집합 내에 있는지 (`int`/`float`의 min/max, `string` 길이, `enum` values, `date` minDate/maxDate) — 여러 번 반복 생성해 범위를 벗어나는 값이 없는지 확인.

### 4. `tests/test_e2e.cpp`

- CTest는 테스트 실행 파일에 바이너리 경로를 인자로 넘겨줄 수 있으므로, `dummy_data_generator` 실행 파일 경로를 인자로 받는다.
- 임시 config(작은 count)와 임시 output 경로로 실제 프로세스를 실행(`std::system`)하고, 종료 코드가 0인지, 출력 파일이 생성되었고 배열 길이가 `count`와 일치하는지 확인.

### 5. CMake 통합

- `enable_testing()`을 루트 `CMakeLists.txt`에 추가.
- 각 테스트 실행 파일을 별도 타겟으로 추가하고 `Config.cpp`/`Generator.cpp`/`DateUtil.cpp`를 함께 컴파일(메인 실행 파일과 소스 공유, 별도 라이브러리로 묶지 않고 PoC 규모에 맞게 소스 재사용).
- `add_test(NAME config COMMAND test_config)` 등으로 등록. E2E 테스트는 `dummy_data_generator` 타겟 경로를 `$<TARGET_FILE:dummy_data_generator>`로 전달.

## 영향 범위

- 신규: `tests/TestUtil.hpp`, `tests/test_config.cpp`, `tests/test_generator.cpp`, `tests/test_e2e.cpp`.
- `CMakeLists.txt`: `enable_testing()` 및 4개 테스트 타겟/등록 추가.
- `CLAUDE.md`: "단일 테스트 실행 방법" (`ctest -R <name>` 등) 반영.

## 완료 기준

- `cmake --build build && ctest --test-dir build`로 전체 테스트가 통과한다.
- `ctest --test-dir build -R config`처럼 이름으로 단일 테스트 그룹만 실행할 수 있다.
- CLAUDE.md의 "Not Yet Decided"에서 테스트 프레임워크 항목이 제거된다.

## 실행 환경 제약

현재 개발 환경에는 cmake/컴파일러가 없어 실제 `ctest` 실행으로 검증하지 못한다. 코드는 표준 C++17만 사용해 작성하며, 로컬(사용자 환경)에서 최초 빌드/테스트 시 문제가 발견되면 후속 커밋으로 수정한다.
