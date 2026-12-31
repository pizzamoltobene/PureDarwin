// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
import Foundation
@_exported import NaturalLanguage

extension NLTokenizer {
    public func enumerateTokens(in range: Range<String.Index>, using callback: (Range<String.Index>, Attributes) -> Bool) {
        guard let source = self.string else { return }
        let utf16Range = NSRange(range, in: source)
        self.__enumerateTokens(in: utf16Range) { raw, attributes, stop in
            guard let token = Range(raw, in: source) else { stop.pointee = true; return }
            if !callback(token, attributes) { stop.pointee = true }
        }
    }
}

extension NLEmbedding {
    public func vector(for string: String) -> [Double]? {
        self.__vector(for: string)?.map { $0.doubleValue }
    }
}
