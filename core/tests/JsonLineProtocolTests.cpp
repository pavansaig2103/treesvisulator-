#include "JsonLineProtocol.h"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <sstream>
#include <string>
#include <vector>

namespace {
std::vector<nlohmann::json> runProtocol(const std::string& input) {
  std::istringstream source(input);
  std::ostringstream destination;
  JsonLineProtocol::run(source, destination);

  std::vector<nlohmann::json> responses;
  std::istringstream lines(destination.str());
  std::string line;
  while (std::getline(lines, line)) {
    responses.push_back(nlohmann::json::parse(line));
  }
  return responses;
}
}  // namespace

TEST(JsonLineProtocolTest, HandlesTreeOperationsAndValidationAcrossRequests) {
  const std::vector<nlohmann::json> responses = runProtocol(
      R"({"requestId":"create","command":"create","treeId":"lab","algorithm":"avl"})"
      "\n"
      R"({"requestId":"insert-root","command":"insert","treeId":"lab","key":10})"
      "\n"
      R"({"command":"insert","treeId":"lab","key":5})"
      "\n"
      R"({"command":"search","treeId":"lab","key":10})"
      "\n"
      R"({"command":"rangeQuery","treeId":"lab","low":0,"high":12})"
      "\n"
      R"({"command":"validate","treeId":"lab"})"
      "\n"
      R"({"command":"remove","treeId":"lab","key":5})"
      "\n"
      R"({"command":"inorder","treeId":"lab"})"
      "\n");

  ASSERT_EQ(responses.size(), 8U);
  EXPECT_TRUE(responses[0]["ok"].get<bool>());
  EXPECT_EQ(responses[0]["requestId"], "create");
  EXPECT_TRUE(responses[3]["data"]["found"].get<bool>());
  EXPECT_EQ(responses[4]["data"]["keys"], (nlohmann::json{5, 10}));
  EXPECT_TRUE(responses[5]["data"]["validation"]["valid"].get<bool>());
  EXPECT_TRUE(responses[6]["data"]["removed"].get<bool>());
  EXPECT_EQ(responses[7]["data"]["keys"], (nlohmann::json{10}));
}

TEST(JsonLineProtocolTest, ReturnsExplicitErrorsAndContinuesProcessing) {
  const std::vector<nlohmann::json> responses = runProtocol(
      R"({"requestId":1,"command":"create","treeId":"invalid","algorithm":"splay"})"
      "\n"
      R"({"requestId":2,"command":"benchmark","algorithm":"bst","workload":"random","datasetSize":-1})"
      "\n"
      R"({"requestId":3,"command":"create","treeId":"valid","algorithm":"bst"})"
      "\n"
      R"({"requestId":4,"command":"unknown","treeId":"valid"})"
      "\n");

  ASSERT_EQ(responses.size(), 4U);
  EXPECT_FALSE(responses[0]["ok"].get<bool>());
  EXPECT_EQ(responses[0]["requestId"], 1);
  EXPECT_NE(responses[0]["error"].get<std::string>().find("Unknown tree algorithm"), std::string::npos);
  EXPECT_FALSE(responses[1]["ok"].get<bool>());
  EXPECT_NE(responses[1]["error"].get<std::string>().find("non-negative"), std::string::npos);
  EXPECT_TRUE(responses[2]["ok"].get<bool>());
  EXPECT_FALSE(responses[3]["ok"].get<bool>());
  EXPECT_NE(responses[3]["error"].get<std::string>().find("Unknown command"), std::string::npos);
}

TEST(JsonLineProtocolTest, EmitsProgressAndMeasuredResultForBenchmarkRequests) {
  const std::vector<nlohmann::json> responses = runProtocol(
      R"({"requestId":"bench-1","command":"benchmark","algorithm":"red-black","workload":"duplicates","datasetSize":20,"seed":9,"sampleCount":3})"
      "\n");

  ASSERT_GT(responses.size(), 1U);
  for (std::size_t index = 0; index + 1 < responses.size(); ++index) {
    EXPECT_EQ(responses[index]["type"], "progress");
    EXPECT_EQ(responses[index]["requestId"], "bench-1");
  }
  const nlohmann::json& response = responses.back();
  ASSERT_TRUE(response["ok"].get<bool>());
  EXPECT_EQ(response["data"]["datasetSize"], 20U);
  EXPECT_EQ(response["data"]["uniqueKeyCount"], 10U);
  EXPECT_EQ(response["data"]["metrics"]["duplicateInsertionAttempts"], 10U);
  EXPECT_EQ(response["data"]["metrics"]["successfulSearches"], 3U);
  EXPECT_EQ(response["data"]["metrics"]["failedDeletions"], 3U);
}

TEST(JsonLineProtocolTest, ReportsMalformedJsonWithoutStoppingTheStream) {
  const std::vector<nlohmann::json> responses = runProtocol(
      "{not-json}\n"
      R"({"command":"create","treeId":"after-error","algorithm":"red-black"})"
      "\n");

  ASSERT_EQ(responses.size(), 2U);
  EXPECT_FALSE(responses[0]["ok"].get<bool>());
  EXPECT_TRUE(responses[1]["ok"].get<bool>());
}

TEST(JsonLineProtocolTest, AnswersEngineReadinessRequests) {
  const std::vector<nlohmann::json> responses = runProtocol(
      R"({"command":"ping"})"
      "\n");

  ASSERT_EQ(responses.size(), 1U);
  EXPECT_TRUE(responses[0]["ok"].get<bool>());
  EXPECT_EQ(responses[0]["data"]["status"], "ready");
}
