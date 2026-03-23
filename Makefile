BAZEL_CACHE_VOL = flagd-devops-cpp_bazel_cache

# 1. builder 이미지 빌드 (최초 1회 또는 builder/Dockerfile 변경 시)
.PHONY: build-builder
build-builder:
	docker compose build builder

# 2. Linux 바이너리 빌드 (builder 컨테이너 사용)
.PHONY: build
build:
	docker run --rm \
		-v $(PWD):/build \
		-v $(BAZEL_CACHE_VOL):/root/.cache/bazel \
		-w /build \
		flag_demo-builder:latest \
		bash -c "bazel build //src:adas_demo --jobs=4 \
			&& cp bazel-bin/src/adas_demo /build/adas_demo \
			&& chmod 755 /build/adas_demo"

# 3. 테스트 실행
.PHONY: test
test:
	docker run --rm \
		-v $(PWD):/build \
		-v $(BAZEL_CACHE_VOL):/root/.cache/bazel \
		-w /build \
		flag_demo-builder:latest \
		bazel test //test:all --test_output=all

# 4. 전체 스택 실행
.PHONY: up
up:
	cp -n flags/flags.json flags/active_flags.json 2>/dev/null || true
	docker compose up --build -d flagd app frontend

# 5. 처음부터 전체 실행 (build → up)
.PHONY: run
run: build up

# 6. 종료
.PHONY: down
down:
	docker compose down
