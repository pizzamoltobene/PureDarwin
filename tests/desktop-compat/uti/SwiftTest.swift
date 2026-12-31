import PDUniformTypeIdentifiers
import Foundation
let s = PDUTType.spreadsheet, p = PDUTType.presentation, w = PDUTType.webP
precondition(s.identifier == "public.spreadsheet" && s.supertypes.isEmpty && s.isDeclared)
precondition(p.identifier == "public.presentation" && p.supertypes.isEmpty && p.isDeclared)
precondition(w.identifier == "org.webmproject.webp" && w.preferredFilenameExtension == "webp" && w.preferredMIMEType == "image/webp")
precondition(w.conforms(to: .image) && w.conforms(to: .data))
precondition(PDUTType(filenameExtension: "WEBP") == w)
precondition(PDUTType(mimeType: "IMAGE/WEBP") == w)
let roundtrip = try JSONDecoder().decode(PDUTType.self, from: JSONEncoder().encode(w))
precondition(roundtrip == w)
print("PASS Swift: spreadsheet/presentation/WebP, conformance, lookup and Codable")
