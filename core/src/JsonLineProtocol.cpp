#include "JsonLineProtocol.h"

#include "BenchmarkRunner.h"
#include "ITree.h"
#include "TreeFactory.h"
#include "TreeValidator.h"
#include "WorkloadGenerator.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {
using Json = nlohmann::json;
using TreeRegistry = std::unordered_map<std::string, std::unique_ptr<ITree>>;

Json optionalInteger(const std::optional<int>& value) {
  return value.has_value() ? Json(*value) : Json(nullptr);
}

std::string colorName(TreeNodeColor color) {
  switch (color) {
    case TreeNodeColor::None:
      return "none";
    case TreeNodeColor::Red:
      return "red";
    case TreeNodeColor::Black:
      return "black";
  }
  throw std::invalid_argument("Unknown tree node color.");
}

Json serializeMetrics(const Metrics& metrics) {
  return {
      {"keyComparisons", metrics.keyComparisons},
      {"rotations", metrics.rotations},
      {"successfulInsertions", metrics.successfulInsertions},
      {"duplicateInsertionAttempts", metrics.duplicateInsertionAttempts},
      {"successfulSearches", metrics.successfulSearches},
      {"unsuccessfulSearches", metrics.unsuccessfulSearches},
      {"successfulDeletions", metrics.successfulDeletions},
      {"failedDeletions", metrics.failedDeletions},
  };
}

Json serializeSnapshot(const TreeSnapshot& snapshot) {
  Json nodes = Json::array();
  for (const TreeNodeSnapshot& node : snapshot.nodes) {
    nodes.push_back({
        {"key", node.key},
        {"parentKey", optionalInteger(node.parentKey)},
        {"leftKey", optionalInteger(node.leftKey)},
        {"rightKey", optionalInteger(node.rightKey)},
        {"color", colorName(node.color)},
        {"storedHeight", optionalInteger(node.storedHeight)},
    });
  }
  return {
      {"algorithm", snapshot.algorithm},
      {"rootKey", optionalInteger(snapshot.rootKey)},
      {"nodes", std::move(nodes)},
      {"nilColor", colorName(snapshot.nilColor)},
      {"nilLinksConsistent", snapshot.nilLinksConsistent},
  };
}

Json serializeValidation(const ValidationResult& validation) {
  return {
      {"valid", validation.valid},
      {"algorithm", validation.algorithm},
      {"errors", validation.errors},
      {"nodesChecked", validation.nodesChecked},
      {"height", validation.height},
  };
}

Json serializeBenchmark(const BenchmarkResult& benchmark) {
  return {
      {"algorithm", benchmark.algorithm},
      {"workload", benchmark.workload},
      {"datasetSize", benchmark.datasetSize},
      {"uniqueKeyCount", benchmark.uniqueKeyCount},
      {"seed", benchmark.seed},
      {"finalTreeHeight", benchmark.finalTreeHeight},
      {"durationsNanoseconds",
       {
           {"insertions", benchmark.insertionDurationNanoseconds},
           {"successfulSearches", benchmark.successfulSearchDurationNanoseconds},
           {"unsuccessfulSearches", benchmark.unsuccessfulSearchDurationNanoseconds},
           {"successfulDeletions", benchmark.successfulDeletionDurationNanoseconds},
           {"failedDeletions", benchmark.failedDeletionDurationNanoseconds},
           {"total", benchmark.totalDurationNanoseconds},
       }},
      {"metrics", serializeMetrics(benchmark.metrics)},
  };
}

std::string requiredString(const Json& request, const char* field) {
  const Json& value = request.at(field);
  if (!value.is_string()) {
    throw std::invalid_argument(std::string("Field '") + field + "' must be a string.");
  }
  return value.get<std::string>();
}

int requiredInt(const Json& request, const char* field) {
  const Json& value = request.at(field);
  if (!value.is_number_integer()) {
    throw std::invalid_argument(std::string("Field '") + field + "' must be an integer.");
  }
  return value.get<int>();
}

std::size_t requiredSize(const Json& request, const char* field) {
  const Json& value = request.at(field);
  if (!value.is_number_integer()) {
    throw std::invalid_argument(std::string("Field '") + field + "' must be a non-negative integer.");
  }
  std::uint64_t parsed = 0;
  if (value.is_number_unsigned()) {
    parsed = value.get<std::uint64_t>();
  } else {
    const std::int64_t signedValue = value.get<std::int64_t>();
    if (signedValue < 0) {
      throw std::invalid_argument(std::string("Field '") + field + "' must be a non-negative integer.");
    }
    parsed = static_cast<std::uint64_t>(signedValue);
  }
  if (parsed > std::numeric_limits<std::size_t>::max()) {
    throw std::out_of_range(std::string("Field '") + field + "' exceeds the supported size range.");
  }
  return static_cast<std::size_t>(parsed);
}

std::uint32_t optionalSeed(const Json& request) {
  if (!request.contains("seed")) {
    return 0;
  }
  const std::size_t value = requiredSize(request, "seed");
  if (value > std::numeric_limits<std::uint32_t>::max()) {
    throw std::out_of_range("Field 'seed' exceeds the supported 32-bit range.");
  }
  return static_cast<std::uint32_t>(value);
}

ITree& requireTree(TreeRegistry& trees, const std::string& treeId) {
  const auto found = trees.find(treeId);
  if (found == trees.end()) {
    throw std::out_of_range("Unknown treeId: " + treeId);
  }
  return *found->second;
}

Json treeState(const ITree& tree) {
  return {
      {"snapshot", serializeSnapshot(tree.snapshot())},
      {"height", tree.height()},
      {"metrics", serializeMetrics(tree.getMetrics())},
  };
}

void writeLine(std::ostream& output, const Json& value) {
  output << value.dump() << '\n' << std::flush;
  if (!output) {
    throw std::runtime_error("Could not write JSON Lines response.");
  }
}

Json handleRequest(const Json& request, TreeRegistry& trees, std::ostream& output) {
  if (!request.is_object()) {
    throw std::invalid_argument("Each request must be a JSON object.");
  }
  const std::string command = requiredString(request, "command");

  if (command == "ping") {
    return {{"status", "ready"}};
  }

  if (command == "create") {
    const std::string treeId = requiredString(request, "treeId");
    if (treeId.empty()) {
      throw std::invalid_argument("Field 'treeId' must not be empty.");
    }
    if (trees.find(treeId) != trees.end()) {
      throw std::invalid_argument("Tree already exists: " + treeId);
    }
    const TreeAlgorithm algorithm = treeAlgorithmFromString(requiredString(request, "algorithm"));
    std::unique_ptr<ITree> tree = createTree(algorithm);
    Json data = {{"treeId", treeId}, {"algorithm", toString(algorithm)}};
    data.update(treeState(*tree));
    trees.emplace(treeId, std::move(tree));
    return data;
  }

  if (command == "benchmark") {
    const TreeAlgorithm algorithm = treeAlgorithmFromString(requiredString(request, "algorithm"));
    const WorkloadType workload = workloadTypeFromString(requiredString(request, "workload"));
    const std::size_t datasetSize = requiredSize(request, "datasetSize");
    const std::uint32_t seed = optionalSeed(request);
    const std::size_t sampleCount = request.contains("sampleCount")
                                        ? requiredSize(request, "sampleCount")
                                        : BenchmarkRunner::DefaultSampleCount;
    const Json requestId = request.value("requestId", Json(nullptr));
    const BenchmarkResult benchmark = BenchmarkRunner::run(
        algorithm,
        workload,
        datasetSize,
        seed,
        sampleCount,
        [&output, &requestId](std::size_t completed, std::size_t total) {
          Json progress = {
              {"type", "progress"},
              {"completed", completed},
              {"total", total},
          };
          if (!requestId.is_null()) {
            progress["requestId"] = requestId;
          }
          writeLine(output, progress);
        });
    return serializeBenchmark(benchmark);
  }

  if (command != "destroy" && command != "insert" && command != "search" &&
      command != "remove" && command != "findMin" && command != "findMax" &&
      command != "predecessor" && command != "successor" && command != "rangeQuery" &&
      command != "inorder" && command != "levelOrder" && command != "height" &&
      command != "snapshot" && command != "metrics" && command != "resetMetrics" &&
      command != "validate") {
    throw std::invalid_argument("Unknown command: " + command);
  }

  const std::string treeId = requiredString(request, "treeId");
  if (command == "destroy") {
    if (trees.erase(treeId) == 0) {
      throw std::out_of_range("Unknown treeId: " + treeId);
    }
    return {{"treeId", treeId}, {"destroyed", true}};
  }

  ITree& tree = requireTree(trees, treeId);
  Json data;
  if (command == "insert") {
    data["inserted"] = tree.insert(requiredInt(request, "key"));
  } else if (command == "search") {
    data["found"] = tree.search(requiredInt(request, "key"));
  } else if (command == "remove") {
    data["removed"] = tree.remove(requiredInt(request, "key"));
  } else if (command == "findMin") {
    data["key"] = optionalInteger(tree.findMin());
  } else if (command == "findMax") {
    data["key"] = optionalInteger(tree.findMax());
  } else if (command == "predecessor") {
    data["key"] = optionalInteger(tree.predecessor(requiredInt(request, "key")));
  } else if (command == "successor") {
    data["key"] = optionalInteger(tree.successor(requiredInt(request, "key")));
  } else if (command == "rangeQuery") {
    const std::vector<int> values = tree.rangeQuery(
        requiredInt(request, "low"),
        requiredInt(request, "high"));
    data["keys"] = values;
  } else if (command == "inorder") {
    data["keys"] = tree.inorder();
  } else if (command == "levelOrder") {
    data["keys"] = tree.levelOrder();
  } else if (command == "height") {
    data["height"] = tree.height();
  } else if (command == "snapshot") {
    data["snapshot"] = serializeSnapshot(tree.snapshot());
  } else if (command == "metrics") {
    data["metrics"] = serializeMetrics(tree.getMetrics());
  } else if (command == "resetMetrics") {
    tree.resetMetrics();
    data["metrics"] = serializeMetrics(tree.getMetrics());
  } else if (command == "validate") {
    data["validation"] = serializeValidation(TreeValidator::validate(tree));
  } else {
    throw std::invalid_argument("Unknown command: " + command);
  }
  data["treeId"] = treeId;
  data["tree"] = treeState(tree);
  return data;
}

Json responseFor(const Json& request, const Json& data, const std::string& command) {
  Json response = {
      {"type", "response"},
      {"ok", true},
      {"command", command},
      {"data", data},
  };
  if (request.is_object() && request.contains("requestId")) {
    response["requestId"] = request["requestId"];
  }
  return response;
}

Json errorResponse(const Json& request, const std::string& message) {
  Json response = {
      {"type", "response"},
      {"ok", false},
      {"error", message},
  };
  if (request.is_object() && request.contains("requestId")) {
    response["requestId"] = request["requestId"];
  }
  return response;
}
}  // namespace

void JsonLineProtocol::run(std::istream& input, std::ostream& output) {
  TreeRegistry trees;
  std::string line;
  while (std::getline(input, line)) {
    Json request = nullptr;
    try {
      request = Json::parse(line);
      const Json data = handleRequest(request, trees, output);
      const std::string command =
          request.is_object() && request.contains("command") && request["command"].is_string()
              ? request["command"].get<std::string>()
              : std::string();
      writeLine(output, responseFor(request, data, command));
    } catch (const std::exception& error) {
      writeLine(output, errorResponse(request, error.what()));
    }
  }
}
