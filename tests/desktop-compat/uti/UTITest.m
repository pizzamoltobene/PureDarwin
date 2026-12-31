#import "PDUTType.h"
int main(void){ @autoreleasepool{
  for(PDUTType *type in @[PDUTTypeSpreadsheet, PDUTTypePresentation, PDUTTypeWebP]){
    NSCAssert(type.isDeclared && !type.isDynamic,@"known type");
    NSCAssert([type isEqual:[PDUTType typeWithIdentifier:type.identifier]],@"lookup");
    printf("%s ext=%s mime=%s parents=%lu\n",type.identifier.UTF8String,type.preferredFilenameExtension.UTF8String?:"nil",type.preferredMIMEType.UTF8String?:"nil",(unsigned long)type.supertypes.count);
  }
  NSCAssert([PDUTTypeSpreadsheet.identifier isEqual:@"public.spreadsheet"] && PDUTTypeSpreadsheet.supertypes.count==0 && !PDUTTypeSpreadsheet.preferredFilenameExtension && !PDUTTypeSpreadsheet.preferredMIMEType,@"spreadsheet abstract");
  NSCAssert([PDUTTypePresentation.identifier isEqual:@"public.presentation"] && PDUTTypePresentation.supertypes.count==0 && !PDUTTypePresentation.preferredFilenameExtension && !PDUTTypePresentation.preferredMIMEType,@"presentation abstract");
  NSCAssert([PDUTTypeWebP.identifier isEqual:@"org.webmproject.webp"] && [PDUTTypeWebP.preferredFilenameExtension isEqual:@"webp"] && [PDUTTypeWebP.preferredMIMEType isEqual:@"image/webp"],@"WebP tags");
  NSCAssert([PDUTTypeWebP conformsToType:PDUTTypeImage] && [PDUTTypeWebP conformsToType:PDUTTypeData] && [PDUTTypeWebP conformsToType:PDUTTypeContent] && [PDUTTypeWebP conformsToType:PDUTTypeItem],@"WebP hierarchy");
  NSCAssert([[PDUTType typeWithFilenameExtension:@"WEBP"] isEqual:PDUTTypeWebP],@"extension lookup");
  NSCAssert([[PDUTType typeWithMIMEType:@"IMAGE/WEBP"] isEqual:PDUTTypeWebP],@"MIME lookup");
  NSCAssert([[PDUTType typeWithFilenameExtension:@"png"] isEqual:PDUTTypePNG],@"existing PNG");
  NSCAssert([[PDUTType typeWithMIMEType:@"application/pdf"] isEqual:PDUTTypePDF],@"existing PDF");
  puts("PASS: 14 checks for declarations, tags, hierarchy, existing PNG/PDF");
}return 0;}
