#include <gtest/gtest.h>

#ifdef _MSC_VER
#include <barrier>
#include <future>
#endif
#include <filesystem>
#include <vector>

void cleanupTestFiles() {
  const std::vector<std::string> testDbs = {
      "test_cine.db", "test_cine.db-wal", "test_cine.db-shm",
      "test_integrity.db", "test_integrity.db-wal", "test_integrity.db-shm",
      "test_toctou.db", "test_toctou.db-wal", "test_toctou.db-shm",
      "test_domain.db", "test_domain.db-wal", "test_domain.db-shm",
      "test_events.db", "test_events.db-wal", "test_events.db-shm"
  };
  std::error_code ec;
  for (const auto& file : testDbs) {
    std::filesystem::remove(file, ec);
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  if (::testing::GTEST_FLAG(list_tests)) {
    return RUN_ALL_TESTS();
  }
  cleanupTestFiles();
#ifdef _MSC_VER
  // En MSVC, std::async utiliza el Windows Thread Pool, que escala gradualmente
  // ante bloqueos; precalentarlo evita falsos timeouts en barreras de 100 hilos.
  {
    constexpr int kPoolThreads = 100;
    std::barrier warmSync(kPoolThreads);
    std::vector<std::future<void>> warmTasks;
    warmTasks.reserve(kPoolThreads);
    for (int i = 0; i < kPoolThreads; ++i) {
      warmTasks.push_back(std::async(std::launch::async, [&warmSync]() {
        warmSync.arrive_and_wait();
      }));
    }
    for (auto& f : warmTasks) {
      f.get();
    }
  }
#endif
  int result = RUN_ALL_TESTS();
  cleanupTestFiles();
  return result;
}
