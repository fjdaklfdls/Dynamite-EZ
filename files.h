@interface NSFileManager:NSObject
+(id)defaultManager;
-(BOOL)createFileAtPath:(NSString*)path contents:(NSData*)contents attributes:(NSDictionary*)attributes;
-(NSDictionary*)attributesOfItemAtPath:(NSString*)path error:(void*)e;
-(NSArray*)contentsOfDirectoryAtPath:(NSString*)path error:(void*)e;
-(BOOL)fileExistsAtPath:(NSString*)path;
-(BOOL)createDirectoryAtPath:(NSString*)path withIntermediateDirectories:(BOOL)n attributes:(id)a error:(void*)e;
-(BOOL)removeItemAtPath:(NSString*)path error:(void*)e;
-(BOOL)moveItemAtPath:(NSString*)path toPath:(NSString*)target error:(void*)e;
@end
@interface NSCharacterSet:NSObject
+(id)whitespaceAndNewlineCharacterSet;
@end
@interface NSMutableData:NSData
-(void)appendData:(NSData*)data;
+(id)dataWithLength:(U)n;
-(void*)mutableBytes;
@end
@interface NSMutableString:NSString
-(void)appendString:(NSString*)v;
-(void)appendFormat:(NSString*)s,...;
@end
@interface NSUUID:NSObject
+(NSUUID*)UUID; -(NSString*)UUIDString;
@end
@interface NSURL:NSObject
+(id)URLWithString:(NSString*)string;
+(id)fileURLWithPath:(NSString*)path;
-(NSString*)host;
-(NSString*)path;
@end
@interface NSFileHandle:NSObject
+(id)fileHandleForReadingAtPath:(NSString*)s;
-(int)fileDescriptor;
+(id)fileHandleForWritingAtPath:(NSString*)s;
-(BOOL)writeData:(NSData*)bytes error:(void*)error;
-(BOOL)closeAndReturnError:(void*)error;
@end
@interface NSOperationQueue:NSObject
+(NSOperationQueue*)mainQueue;
-(void)setMaxConcurrentOperationCount:(long)count;
-(void)addOperationWithBlock:(void(^)(void))block;
@end
@interface NSHTTPURLResponse:NSObject
-(long)statusCode;
-(NSURL*)URL;
@end
@interface NSURLSessionDownloadTask:NSObject
-(void)resume;
-(void)cancel;
@end
@interface NSURLSession:NSObject
+(NSURLSession*)sharedSession;
-(NSURLSessionDownloadTask*)downloadTaskWithURL:(NSURL*)url completionHandler:(void(^)(NSURL*,NSHTTPURLResponse*,id))handler;
@end
@interface NSXMLParser:NSObject
-(id)initWithData:(NSData*)data;
-(void)setDelegate:(id)delegate;
-(void)setShouldResolveExternalEntities:(BOOL)v;
-(BOOL)parse; -(void)abortParsing;
@end
@class UIViewController;
@interface UIPresentationController:NSObject
-(void)setDelegate:(id)delegate;
-(UIViewController*)presentedViewController;
@end
@interface UIViewController:NSObject
-(UIPresentationController*)presentationController;
-(UIViewController*)presentedViewController;
-(UIView*)viewIfLoaded;
-(BOOL)isBeingPresented;
-(BOOL)isBeingDismissed;
-(void)dismissViewControllerAnimated:(BOOL)b completion:(void(^)(void))done;
-(void)presentViewController:(UIViewController*)v animated:(BOOL)b completion:(void(^)(void))done;
@end
@interface UIView(DTWindow)
-(UIViewController*)rootViewController;
-(UIView*)window;
@end
@interface UTType:NSObject
+(UTType*)typeWithFilenameExtension:(NSString*)ext;
@end
@interface UIDocumentPickerViewController:UIViewController
-(id)initForExportingURLs:(NSArray*)urls asCopy:(BOOL)copy;
-(id)initForOpeningContentTypes:(NSArray*)types asCopy:(BOOL)copy;
-(void)setAllowsMultipleSelection:(BOOL)multiple;
-(void)setDelegate:(id)delegate;
@end
@interface UIAlertAction:NSObject
+(id)actionWithTitle:(NSString*)title style:(long)style handler:(void(^)(UIAlertAction*))handler;
@end
@interface UIAlertController:UIViewController
+(id)alertControllerWithTitle:(NSString*)title message:(NSString*)msg preferredStyle:(long)style;
-(void)addAction:(UIAlertAction*)action;
@end
extern unsigned char *CC_SHA256(const void *p,unsigned n,unsigned char *digest);
extern NSString *NSTemporaryDirectory(void);
extern double strtod(const char *s,char **end);
