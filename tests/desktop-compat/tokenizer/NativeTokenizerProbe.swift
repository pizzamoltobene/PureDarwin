// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
// Native reference probe. Run against the platform SDK, not a compatibility shim.
// xcrun swiftc -O NativeTokenizerProbe.swift -o /tmp/pd-nl-reference
// /tmp/pd-nl-reference > /tmp/pd-nl-reference.json
import Foundation
import NaturalLanguage

struct Token: Codable {
    let location: Int
    let length: Int
    let attributes: UInt
    init(_ range: Range<String.Index>, _ text: String, _ attributes: UInt = 0) {
        let ns = NSRange(range, in: text)
        self.location = ns.location
        self.length = ns.length
        self.attributes = attributes
    }
}
struct Sample: Codable {
    let name: String
    let language: String
    let text: String
    let unit: Int
    let all: [Token]
    let intersecting: [Token]
    let queryLocation: Int
    let queryLength: Int
    let stoppedAfterFirst: Int
    let at: [Token]
}
struct Report: Codable {
    let word: Int
    let sentence: Int
    let paragraph: Int
    let document: Int
    let emoji: UInt
    let numeric: UInt
    let symbolic: UInt
    let samples: [Sample]
}
let examples: [(String, NLLanguage, String)] = [
    ("english", .english, "Hello, world! 42 cats.\nNext paragraph."),
    ("russian", .russian, "Привет, мир! 42 кота.\nВторая строка."),
    ("japanese", .japanese, "今日は晴れです。東京に行きます。"),
    ("unicode", .english, "A cafe\u{301} 👩‍💻 123 $10.50 🇨🇦."),
    ("whitespace", .english, "  alpha\t beta\r\n\r\ngamma  "),
    ("empty", .english, "")
]
var samples: [Sample] = []
for (name, language, text) in examples {
    for unit in [NLTokenUnit.word, .sentence, .paragraph, .document] {
        let tokenizer = NLTokenizer(unit: unit)
        tokenizer.string = text
        tokenizer.setLanguage(language)
        let full = text.startIndex..<text.endIndex
        var all: [Token] = []
        tokenizer.enumerateTokens(in: full) { range, attributes in
            all.append(Token(range, text, attributes.rawValue))
            return true
        }
        var stopped = 0
        tokenizer.enumerateTokens(in: full) { _, _ in
            stopped += 1
            return false
        }
        let lo = text.index(text.startIndex, offsetBy: min(1, text.count))
        let hi = text.index(text.startIndex, offsetBy: min(5, text.count))
        let query = lo..<hi
        let nsq = NSRange(query, in: text)
        let intersecting = tokenizer.tokens(for: query).map { Token($0, text) }
        let at = all.compactMap { token -> Token? in
            guard let r = Range(NSRange(location: token.location, length: token.length), in: text),
                  !r.isEmpty else { return nil }
            return Token(tokenizer.tokenRange(at: r.lowerBound), text)
        }
        samples.append(Sample(name: name, language: language.rawValue, text: text,
                              unit: unit.rawValue, all: all, intersecting: intersecting,
                              queryLocation: nsq.location, queryLength: nsq.length,
                              stoppedAfterFirst: stopped, at: at))
    }
}
let report = Report(word: NLTokenUnit.word.rawValue, sentence: NLTokenUnit.sentence.rawValue,
                    paragraph: NLTokenUnit.paragraph.rawValue, document: NLTokenUnit.document.rawValue,
                    emoji: NLTokenizer.Attributes.emoji.rawValue,
                    numeric: NLTokenizer.Attributes.numeric.rawValue,
                    symbolic: NLTokenizer.Attributes.symbolic.rawValue, samples: samples)
let encoder = JSONEncoder()
encoder.outputFormatting = [.prettyPrinted, .sortedKeys]
let bytes = try encoder.encode(report)
FileHandle.standardOutput.write(bytes)
FileHandle.standardOutput.write(Data([10]))
