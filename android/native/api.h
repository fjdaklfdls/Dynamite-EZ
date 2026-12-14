#define APIS(X) \
 X(Obj,domain_get,(void)) X(Obj,thread_current,(void)) X(Obj,object_new,(Obj)) \
 X(void,runtime_class_init,(Obj)) \
 X(Obj,domain_assembly_open,(Obj,const char*)) X(Obj,assembly_get_image,(Obj)) \
 X(Obj,class_from_name,(Obj,const char*,const char*)) X(Obj,class_get_type,(Obj)) \
 X(Obj,type_get_object,(Obj)) X(Obj,object_get_class,(Obj)) \
 X(Obj,class_get_field_from_name,(Obj,const char*)) X(void,field_get_value,(Obj,Obj,void*)) \
 X(Obj,class_get_methods,(Obj,Obj*)) X(const char*,method_get_name,(Obj)) \
 X(unsigned,method_get_param_count,(Obj)) X(Obj,method_get_param,(Obj,unsigned)) \
 X(int,type_get_type,(Obj)) X(Obj,runtime_invoke,(Obj,Obj,void**,Obj*)) \
 X(unsigned,array_length,(Obj)) X(Obj,array_new,(Obj,U)) \
 X(const unsigned short*,string_chars,(Obj)) X(int,string_length,(Obj)) X(Obj,string_new,(const char*)) \
 X(void,field_static_get_value,(Obj,void*)) X(Obj,get_corlib,(void)) \
 X(void,field_static_set_value,(Obj,void*)) X(void,field_set_value,(Obj,Obj,void*)) \
 X(Obj,object_unbox,(Obj)) X(U,gchandle_new,(Obj,BOOL)) X(U,gchandle_new_weakref,(Obj,BOOL)) X(Obj,gchandle_get_target,(U)) X(void,gchandle_free,(U))
