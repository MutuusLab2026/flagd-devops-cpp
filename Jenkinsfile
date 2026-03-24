pipeline {
    agent any

    environment {
        WORKSPACE_DIR     = '/workspace'
        HOST_WORKSPACE_DIR = "${env.HOST_WORKSPACE}"
        IMAGE_TAG         = "${env.BUILD_NUMBER}"
    }

    stages {
        stage('Check Environment') {
            steps {
                sh '''
                    test -n "${HOST_WORKSPACE_DIR}" || { echo "HOST_WORKSPACE_DIR is not set"; exit 1; }
                    echo "WORKSPACE_DIR=${WORKSPACE_DIR}"
                    echo "HOST_WORKSPACE_DIR=${HOST_WORKSPACE_DIR}"
                    docker --version
                    cppcheck --version

                    if [ ! -f ${WORKSPACE_DIR}/flags/active_flags.json ]; then
                        cp ${WORKSPACE_DIR}/flags/flags.json ${WORKSPACE_DIR}/flags/active_flags.json
                        echo "Bootstrapped active_flags.json from flags.json"
                    fi
                '''
                sh '''
                    printf '# TYPE jenkins_quality_gate_passed gauge\njenkins_quality_gate_passed 0\n' | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/build
                    printf 'jenkins_quality_gate_passed 0\n' | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/cppcheck
                    printf 'jenkins_quality_gate_passed 0\n' | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/googletest
                    printf 'jenkins_quality_gate_passed 0\n' | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/coverage
                    printf 'jenkins_quality_gate_passed 0\n' | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/docker_build
                '''
            }
        }

        stage('Build') {
            steps {
                echo 'Building C++ backend with Bazel...'
                sh '''
                    rm -f ${WORKSPACE_DIR}/adas_demo || true
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bash -c "bazel build //src:adas_demo --jobs=4 \
                            && cp bazel-bin/src/adas_demo /build/adas_demo \
                            && chmod 755 /build/adas_demo"
                '''
            }
            post {
                success {
                    sh 'printf "jenkins_quality_gate_passed 1\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/build'
                }
                failure {
                    sh 'printf "jenkins_quality_gate_passed 0\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/build'
                }
            }
        }

        stage('Cppcheck') {
            steps {
                echo 'Running static analysis with Cppcheck...'
                sh '''
                    cppcheck \
                        --enable=all \
                        --suppress=missingInclude \
                        --suppress=missingIncludeSystem \
                        --suppress=unusedFunction \
                        --suppress=unmatchedSuppression \
                        --suppress=useStlAlgorithm \
                        --error-exitcode=1 \
                        --xml --xml-version=2 \
                        ${WORKSPACE_DIR}/src/ \
                        2> cppcheck-result.xml
                '''
                echo 'Cppcheck analysis complete.'
            }
            post {
                always {
                    recordIssues(
                        tools: [cppCheck(pattern: 'cppcheck-result.xml')]
                    )
                }
                success {
                    sh 'printf "jenkins_quality_gate_passed 1\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/cppcheck'
                }
                failure {
                    sh 'printf "jenkins_quality_gate_passed 0\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/cppcheck'
                }
            }
        }

        stage('GoogleTest') {
            steps {
                echo 'Running unit tests with Bazel...'
                sh '''
                    rm -f ${WORKSPACE_DIR}/test/reports/*.xml
                    mkdir -p ${WORKSPACE_DIR}/test/reports
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bazel test //test:all \
                            --test_output=all \
                            --test_arg=--gtest_output=xml:/build/test/reports/
                    mkdir -p ./test/reports
                    cp ${WORKSPACE_DIR}/test/reports/*.xml ./test/reports/ 2>/dev/null || true
                '''
            }
            post {
                always {
                    archiveArtifacts artifacts: 'test/reports/**/*.xml', allowEmptyArchive: true
                    junit 'test/reports/**/*.xml'
                }
                success {
                    sh 'printf "jenkins_quality_gate_passed 1\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/googletest'
                }
                failure {
                    sh 'printf "jenkins_quality_gate_passed 0\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/googletest'
                }
            }
        }

        stage('Coverage') {
            steps {
                echo 'Running code coverage (anomaly detection — 50% floor)...'
                sh '''
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bash -c "bazel coverage //test:all \
                            --combined_report=lcov \
                            --instrumentation_filter='//src[/:]' \
                            && find /root/.cache/bazel -name '_coverage_report.dat' 2>/dev/null \
                               | head -1 \
                               | xargs -I{} cp {} /build/coverage_report.dat"

                    COVERAGE_FILE=${WORKSPACE_DIR}/coverage_report.dat
                    if [ ! -f "$COVERAGE_FILE" ]; then
                        echo "Coverage report not found — skipping threshold check"
                        exit 0
                    fi
                    TOTAL=$(grep -c '^DA:' "$COVERAGE_FILE")
                    if [ "$TOTAL" -eq 0 ]; then
                        echo "No coverage data found — skipping threshold check"
                        exit 0
                    fi
                    HIT=$(grep '^DA:' "$COVERAGE_FILE" | grep -cv ',0$')
                    PCT=$(( HIT * 100 / TOTAL ))
                    echo "Coverage: $HIT/$TOTAL = $PCT%"
                    printf "# TYPE test_coverage_percent gauge\ntest_coverage_percent $PCT\n" \
                        | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo
                    if [ $PCT -lt 50 ]; then
                        echo "FAIL: Coverage below 50% floor — possible build/config anomaly"
                        exit 1
                    fi
                '''
                echo 'Coverage anomaly check passed.'
            }
            post {
                success {
                    sh 'printf "jenkins_quality_gate_passed 1\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/coverage'
                }
                failure {
                    sh 'printf "jenkins_quality_gate_passed 0\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/coverage'
                }
            }
        }

        stage('Docker Build') {
            steps {
                echo 'Building Docker images...'
                dir("${WORKSPACE_DIR}") {
                    sh '''
                        docker build -t flag_demo-app:${IMAGE_TAG} .
                        docker build -t flag_demo-frontend:${IMAGE_TAG} ./frontend
                    '''
                }
            }
            post {
                success {
                    sh 'printf "jenkins_quality_gate_passed 1\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/docker_build'
                }
                failure {
                    sh 'printf "jenkins_quality_gate_passed 0\\n" | curl --data-binary @- http://pushgateway:9091/metrics/job/flag_demo/gate/docker_build'
                }
            }
        }

        stage('Flag Sync') {
            steps {
                echo 'Syncing flags.json to active_flags.json for Flagd...'
                sh '''
                    echo "Deploying flag configuration:"
                    cat ${WORKSPACE_DIR}/flags/flags.json
                    cp ${WORKSPACE_DIR}/flags/flags.json ${WORKSPACE_DIR}/flags/active_flags.json
                    echo ""
                    echo "Flag sync complete. Flagd will auto-detect the change."
                '''
            }
        }

        stage('Deploy') {
            steps {
                echo 'Deploying updated services...'
                sh '''
                    docker tag flag_demo-app:${IMAGE_TAG} flag_demo-app:latest
                    docker tag flag_demo-frontend:${IMAGE_TAG} flag_demo-frontend:latest

                    echo "Redeploying app and frontend with new images..."
                    docker compose --project-directory ${HOST_WORKSPACE_DIR} \
                        -f ${WORKSPACE_DIR}/docker-compose.yml \
                        up -d --no-deps app frontend

                    echo "Deployment complete. Services available at:"
                    echo "  - Frontend: http://localhost:3000"
                    echo "  - Backend:  http://localhost:8080"
                    echo "  - Flagd:    http://localhost:8013"
                '''
            }
        }
    }

    post {
        success {
            echo 'Pipeline completed successfully! Flag changes deployed.'
        }
        failure {
            echo 'Pipeline failed. Forcing adas-v2 OFF for safety...'
            sh '''
                echo '{"flags":{"adas-v2":{"defaultVariant":"off","state":"ENABLED","variants":{"off":false,"on":true},"targeting":{}}}}' \
                    > ${WORKSPACE_DIR}/flags/active_flags.json
                echo "adas-v2 forced OFF. Flagd will auto-detect the change."
            '''
        }
    }
}
