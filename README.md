# OpenFeature Log Level Demo (C++)

Feature Flag(OpenFeature + Flagd)를 활용한 **로그 레벨 동적 전환 데모**.
flags.json 변경을 GitHub PR → Jenkins CI/CD 파이프라인을 통해 배포하면, **코드 변경 없이** 로그 레벨이 ERROR → DEBUG로 실시간 전환된다.

---

## 실행 방법

Docker Desktop이 설치되어 있으면 바로 실행 가능합니다.
이 저장소는 **비공개(private)** 이므로, Jenkins CI/CD 연동을 위해 GitHub Personal Access Token이 필요합니다.

### 1. GitHub Personal Access Token (Classic) 발급

> *classic 토큰을 발급을 추천합니다*


1. GitHub → Settings → Developer settings → Personal access tokens → **Tokens (classic)**
2. **Generate new token (classic)** 클릭
3. `repo` 권한 체크 → 토큰 생성
4. 생성된 토큰(`ghp_...`)을 복사 (이후 다시 볼 수 없음)

### 2. 저장소 클론 및 환경변수 설정

```bash
# 저장소 클론
git clone https://github.com/MutuusLab2026/flagd-devops-cpp.git
cd flagd-devops-cpp

# 환경변수 설정
cp .env.example .env          # .env.example 파일을 .env로 복사
vi .env                        # .env 파일을 열어서 아래 두 항목 설정
```

`.env` 파일 내용:
```
JENKINS_ADMIN_PASSWORD=원하는비밀번호
GITHUB_TOKEN=ghp_발급받은토큰
```

### 3. 실행

```bash
# 전체 서비스 백그라운드 실행
docker-compose up -d

# 서비스 종료
docker-compose down
```

---

## 접속 URL

| URL | 용도 |
|-----|------|
| `http://localhost:3000` | 로그 레벨 전환 데모 화면 |
| `http://localhost:8081` | Jenkins Blue Ocean (CI/CD 파이프라인) |
| `http://localhost:8080` | C++ 백엔드 API |
| `http://localhost:8013` | Flagd 서버 |

- Jenkins 계정: `admin` / `.env`에 설정한 비밀번호

---

## 데모 시나리오

### Flag OFF (기본) — ERROR만 표시
```
14:32:01 [ERROR] Connection timeout to DB replica-3
14:32:04 [ERROR] Retry failed for request #8821
```

### Flag ON (디버그) — 전체 로그 표시
```
14:33:01 [DEBUG] DB query: SELECT * FROM users LIMIT 10
14:33:02 [INFO]  Health check passed for replica-1
14:33:02 [WARN]  replica-3 health check slow (980ms)
14:33:03 [ERROR] Connection timeout to DB replica-3
14:33:04 [DEBUG] Fallback to replica-1 for read queries
```

### CI/CD 흐름으로 Flag 전환
```
1. localhost:3000 → ERROR 로그만 보이는 상태
2. flags.json 수정 (defaultVariant: "off" → "on")
3. git commit & push → GitHub PR 생성
4. Jenkins 파이프라인 자동 실행 (Build → Cppcheck → Test → Docker → Deploy)
5. 배포 완료 → DEBUG/INFO/WARN/ERROR 전체 로그 스트리밍
6. 롤백: "on" → "off" → 동일 파이프라인 → ERROR만 표시로 복귀
```

---

## 기술 스택

| 구분 | 기술 | 용도 |
|------|------|------|
| Backend | C++ (cpp-httplib) | HTTP 서버 + 로그 시뮬레이터 + SSE |
| SDK | OpenFeature C++ SDK | Feature Flag 표준 API |
| Provider | FlagdProvider (직접 구현) | Flagd HTTP API 통신 |
| FMS | Flagd | 플래그 관리 서버 (Docker) |
| Frontend | HTML/JS + SSE | 실시간 로그 스트림 뷰어 |
| Build | Bazel 8.6.0 | C++ 빌드 시스템 |
| Test | GoogleTest | 단위 테스트 3종 |
| Static Analysis | Cppcheck | C++ 정적 분석 |
| CI/CD | Jenkins Blue Ocean | 파이프라인 실행/시각화 |
| Container | Docker + docker-compose | 전체 서비스 오케스트레이션 |

---

## 아키텍처 / 워크플로우

```
┌─ Docker Compose ────────────────────────────────────────────────────┐
│                                                                     │
│  flags/flags.json ◄── git push로 변경 → Jenkins 파이프라인 배포     │
│       │       │                                                     │
│    (volume) (volume)                                                │
│       ▼       ▼                                                     │
│  ┌──────────┐    ┌─────────────────────────────────────────────┐   │
│  │  flagd   │    │  C++ 백엔드 (app:8080)                      │   │
│  │  :8013   │    │                                             │   │
│  │          │◄───│  OpenFeature SDK                            │   │
│  │  Flag    │HTTP│    └─ FlagdProvider (직접 구현)              │   │
│  │  관리    │───►│         POST /ResolveBoolean                │   │
│  │  서버    │    │                                             │   │
│  └──────────┘    │  로그 시뮬레이터 → SSE 스트림               │   │
│                  │  flag OFF: ERROR만 / flag ON: 전체 로그      │   │
│                  └────────────────┬────────────────────────────┘   │
│                                   │ proxy                          │
│  ┌────────────────────────────────┴───────────────────────────┐   │
│  │  nginx - frontend (:3000)                                  │   │
│  │  /        → 정적 파일 (HTML/JS/CSS)                        │   │
│  │  /api/*   → 백엔드 프록시                                  │   │
│  └────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  ┌────────────────────────────────────────────────────────────┐   │
│  │  Jenkins Blue Ocean (:8081)                                │   │
│  │  GitHub push 감지 → 파이프라인 자동 실행                    │   │
│  │  Build → Cppcheck → Test → Docker Build → Flag Sync → Deploy│  │
│  └────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────┘
                         ▲
                         │ http://localhost:3000
              ┌──────────┴──────────┐
              │  브라우저            │
              │  실시간 로그 뷰어   │  ◄── SSE 스트림
              │  Flag 상태 표시     │  ◄── 2초 폴링
              └─────────────────────┘
```

### 의존관계

```
src/main.cpp + src/provider/flagd_provider.cpp
├── openfeature_cpp_sdk (cpp-sdk/)  ← OpenFeature 표준 인터페이스
│   └── FeatureProvider, Client, OpenFeatureAPI, ResolutionDetails
├── cpp-httplib (third_party/)      ← HTTP 서버/클라이언트
├── nlohmann_json                   ← JSON 파싱 (Bazel Registry 자동 다운로드)
├── googletest                      ← 단위 테스트 (Bazel Registry 자동 다운로드)
└── abseil-cpp                      ← SDK 내부 의존성 (Bazel Registry 자동 다운로드)
```

FlagdProvider는 **OpenFeature 표준 인터페이스**(cpp-sdk)를 상속하여 구현.
Provider 교체만으로 flagd 외 다른 Flag 관리 시스템으로 전환 가능.

---

## 프로젝트 구조

```
flagd-devops-cpp/
├── MODULE.bazel                # Bazel 모듈 설정
├── .bazelrc                    # C++17 빌드 옵션
├── .bazelversion               # Bazel 8.6.0
├── Dockerfile                  # 백엔드 멀티스테이지 빌드
├── docker-compose.yml          # flagd + app + frontend + jenkins
├── Jenkinsfile                 # CI/CD 파이프라인 (6 Stage)
├── flags/
│   └── flags.json              # debug-mode 플래그 정의
├── src/
│   ├── main.cpp                # HTTP 서버 + 로그 시뮬레이터 + SSE
│   ├── BUILD
│   └── provider/
│       ├── flagd_provider.h    # FlagdProvider 헤더
│       ├── flagd_provider.cpp  # FlagdProvider 구현 (HTTP)
│       └── BUILD
├── test/
│   ├── flagd_provider_test.cpp # GoogleTest 3종
│   └── BUILD
├── frontend/
│   ├── index.html              # 로그 뷰어 UI
│   ├── app.js                  # SSE 수신 + Flag 폴링
│   ├── style.css               # 다크 테마 스타일
│   ├── Dockerfile              # nginx:alpine
│   └── nginx.conf              # 리버스 프록시
├── jenkins/
│   ├── Dockerfile              # Jenkins + Docker CLI + Cppcheck
│   ├── plugins.txt             # Jenkins 플러그인 목록
│   └── casc.yaml               # Jenkins 자동 설정 (CasC)
├── third_party/
│   └── cpp-httplib/            # HTTP 라이브러리 (vendored)
├── cpp-sdk/                    # OpenFeature C++ SDK
└── Docs/
    ├── PRD.md                  # 프로젝트 요구사항 정의서
    └── Memory.md               # 진행 기록
```
