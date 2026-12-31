// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
import Foundation
@_exported import NaturalLanguage

@main struct OverlayTest {
  static func main() throws {
    let json = try JSONSerialization.jsonObject(with: Data(contentsOf: URL(fileURLWithPath: "reference.json"))) as! [String: Any]
    let samples = json["samples"] as! [[String: Any]]
    for sample in samples {
      let text = sample["text"] as! String
      let tokenizer = NLTokenizer(unit: NLTokenUnit(rawValue: sample["unit"] as! Int)!)
      tokenizer.string = text
      tokenizer.setLanguage(NLLanguage(rawValue: sample["language"] as! String))
      var ranges: [[String: Int]] = []
      tokenizer.enumerateTokens(in: text.startIndex..<text.endIndex) { range, attrs in
        let ns = NSRange(range, in: text)
        ranges.append(["location": ns.location, "length": ns.length, "attributes": Int(attrs.rawValue)])
        return true
      }
      precondition(ranges == (sample["all"] as! [[String: Int]]), "token mismatch: \(sample["name"]!) \(sample["unit"]!)")
      var count = 0
      tokenizer.enumerateTokens(in: text.startIndex..<text.endIndex) { _, _ in count += 1; return false }
      precondition(count == sample["stoppedAfterFirst"] as! Int, "stop mismatch")
    }
    print("PASS: \(samples.count) native token and stop cases")
    if let embedding = NLEmbedding.wordEmbedding(for: .english) {
      let original = embedding.__vector(for: "computer")?.map { $0.doubleValue }
      let wrapped = embedding.vector(for: "computer")
      precondition(original == wrapped)
      print("PASS: vector forwards to native embedding (\(wrapped?.count ?? 0) values)")
    } else {
      print("SKIP: native English embedding model unavailable; no fabricated vector")
    }
  }
}
