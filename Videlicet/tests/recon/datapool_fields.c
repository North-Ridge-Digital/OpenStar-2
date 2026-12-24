// DataField::fireHandlers @ 1000b880

/* public: void __thiscall DataField::fireHandlers(bool,int,int) */

void __thiscall DataField::fireHandlers(DataField *this,bool param_1,int param_2,int param_3)

{
  int iVar1;
  int iVar2;
  undefined4 *puVar3;
  undefined3 in_stack_00000005;
  int iStack_4;
  
                    /* 0xb880  222  ?fireHandlers@DataField@@QAEX_NHH@Z */
  if (*(int *)(this + 0x7c) != 0) {
    if (param_3 < param_2) {
      param_3 = param_2;
    }
    iStack_4 = *(int *)(*(int *)(this + 0x70) + 8);
    iVar2 = (**(code **)(*(int *)this + 0x14))();
    iVar1 = *(int *)(this + 0x70);
    puVar3 = (undefined4 *)**(undefined4 **)(iVar1 + 4);
    if (iVar2 == 1) {
      param_3 = iStack_4;
      if (0 < iStack_4) {
        do {
          if (iVar1 == 0) {
            _invalid_parameter_noinfo();
          }
          if (puVar3 == *(undefined4 **)(iVar1 + 4)) {
            _invalid_parameter_noinfo();
          }
          (**(code **)(*(int *)puVar3[2] + 4))(this,_param_1);
          if (puVar3 == *(undefined4 **)(iVar1 + 4)) {
            _invalid_parameter_noinfo();
          }
          param_3 = param_3 + -1;
          puVar3 = (undefined4 *)*puVar3;
        } while (param_3 != 0);
        return;
      }
    }
    else if (0 < iStack_4) {
      do {
        if (iVar1 == 0) {
          _invalid_parameter_noinfo();
        }
        if (puVar3 == *(undefined4 **)(iVar1 + 4)) {
          _invalid_parameter_noinfo();
        }
        (**(code **)(*(int *)puVar3[2] + 8))(this,_param_1,param_2,param_3);
        if (puVar3 == *(undefined4 **)(iVar1 + 4)) {
          _invalid_parameter_noinfo();
        }
        iStack_4 = iStack_4 + -1;
        puVar3 = (undefined4 *)*puVar3;
      } while (iStack_4 != 0);
    }
  }
  return;
}


// DataField::fireHandlers @ 1000b9c0

/* public: void __thiscall DataField::fireHandlers(bool) */

void __thiscall DataField::fireHandlers(DataField *this,bool param_1)

{
  int iVar1;
  undefined4 *puVar2;
  undefined3 in_stack_00000005;
  int local_4;
  
                    /* 0xb9c0  221  ?fireHandlers@DataField@@QAEX_N@Z */
  if (*(int *)(this + 0x7c) != 0) {
    iVar1 = *(int *)(this + 0x70);
    local_4 = *(int *)(iVar1 + 8);
    puVar2 = (undefined4 *)**(undefined4 **)(iVar1 + 4);
    if (0 < local_4) {
      do {
        if (iVar1 == 0) {
          _invalid_parameter_noinfo();
        }
        if (puVar2 == *(undefined4 **)(iVar1 + 4)) {
          _invalid_parameter_noinfo();
        }
        (**(code **)(*(int *)puVar2[2] + 4))(this,_param_1);
        if (puVar2 == *(undefined4 **)(iVar1 + 4)) {
          _invalid_parameter_noinfo();
        }
        local_4 = local_4 + -1;
        puVar2 = (undefined4 *)*puVar2;
      } while (local_4 != 0);
    }
  }
  return;
}


// DataField::countNotifyOnValueChange @ 1000baa0

/* public: void __thiscall DataField::countNotifyOnValueChange(void) */

void __thiscall DataField::countNotifyOnValueChange(DataField *this)

{
  int iVar1;
  undefined4 *puVar2;
  int local_4;
  
                    /* 0xbaa0  178  ?countNotifyOnValueChange@DataField@@QAEXXZ */
  iVar1 = *(int *)(this + 0x70);
  local_4 = *(int *)(iVar1 + 8);
  *(undefined4 *)(this + 0x80) = 0;
  puVar2 = (undefined4 *)**(undefined4 **)(iVar1 + 4);
  if (0 < local_4) {
    do {
      if (iVar1 == 0) {
        _invalid_parameter_noinfo();
      }
      if (puVar2 == *(undefined4 **)(iVar1 + 4)) {
        _invalid_parameter_noinfo();
      }
      if (*(int *)(puVar2[2] + 0x70) != 0) {
        *(int *)(this + 0x80) = *(int *)(this + 0x80) + 1;
      }
      if (puVar2 == *(undefined4 **)(iVar1 + 4)) {
        _invalid_parameter_noinfo();
      }
      local_4 = local_4 + -1;
      puVar2 = (undefined4 *)*puVar2;
    } while (local_4 != 0);
  }
  return;
}


// DataField::setData @ 1000bb10

/* public: virtual void __thiscall DataField::setData(class std::vector<char *,class
   std::allocator<char *> > *,int,int) */

void __thiscall
DataField::setData(DataField *this,vector<char*,std::allocator<char*>_> *param_1,int param_2,
                  int param_3)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  
                    /* 0xbb10  456
                       ?setData@DataField@@UAEXPAV?$vector@PADV?$allocator@PAD@std@@@std@@HH@Z */
  iVar1 = *(int *)(this + 0x88);
  if (iVar1 != 0) {
    puVar3 = (undefined4 *)**(undefined4 **)(iVar1 + 4);
    while( true ) {
      puVar2 = *(undefined4 **)(*(int *)(this + 0x88) + 4);
      if ((iVar1 == 0) || (iVar1 != *(int *)(this + 0x88))) {
        _invalid_parameter_noinfo();
      }
      if (puVar3 == puVar2) break;
      if (iVar1 == 0) {
        _invalid_parameter_noinfo();
      }
      if (puVar3 == *(undefined4 **)(iVar1 + 4)) {
        _invalid_parameter_noinfo();
      }
      if ((int *)puVar3[2] != (int *)0x0) {
        (**(code **)(*(int *)puVar3[2] + 0x2c))(param_1,param_2,param_3);
      }
      if (puVar3 == *(undefined4 **)(iVar1 + 4)) {
        _invalid_parameter_noinfo();
      }
      puVar3 = (undefined4 *)*puVar3;
    }
  }
  return;
}


// DataValue::init @ 1000c170

/* public: static void __cdecl DataValue::init(void) */

void __cdecl DataValue::init(void)

{
  DataType *this;
  void *local_c;
  undefined1 *puStack_8;
  undefined4 local_4;
  
                    /* 0xc170  373  ?init@DataValue@@SAXXZ */
  local_4 = 0xffffffff;
  puStack_8 = &LAB_100196ab;
  local_c = ExceptionList;
  ExceptionList = &local_c;
  if (classType == (DataType *)0x0) {
    DataField::init();
    this = operator_new(0x20);
    local_4 = 0;
    if (this == (DataType *)0x0) {
      classType = (DataType *)0x0;
    }
    else {
      if (DataField::classType == (DataType *)0x0) {
        DataField::init();
      }
      DataType::DataType(this,DataField::classType,"DataValue");
      *(undefined ***)this = DataClassType<DataValue,DataField>::vftable;
      classType = this;
    }
  }
  ExceptionList = local_c;
  return;
}


// DataValue::setData @ 1000c200

/* public: virtual void __thiscall DataValue::setData(class std::vector<char *,class
   std::allocator<char *> > *,int,int) */

void __thiscall
DataValue::setData(DataValue *this,vector<char*,std::allocator<char*>_> *param_1,int param_2,
                  int param_3)

{
  int iVar1;
  int iVar2;
  vector<char*,std::allocator<char*>_> *pvVar3;
  bool bVar4;
  int iVar5;
  uint uVar6;
  int local_10;
  bool local_8;
  
                    /* 0xc200  468
                       ?setData@DataValue@@UAEXPAV?$vector@PADV?$allocator@PAD@std@@@std@@HH@Z */
  pvVar3 = param_1;
  DataField::setData((DataField *)this,param_1,param_2,param_3);
  if (*(int *)(param_1 + 4) == 0) {
    local_10 = 0;
  }
  else {
    local_10 = *(int *)(param_1 + 8) - *(int *)(param_1 + 4) >> 2;
  }
  iVar5 = *(int *)(*(int *)(this + 0x8c) + 4);
  if (iVar5 == 0) {
    iVar5 = 0;
  }
  else {
    iVar5 = (*(int *)(*(int *)(this + 0x8c) + 8) - iVar5) / 0x1c;
  }
  *(undefined4 *)(this + 0x7c) = 1;
  if (param_3 == -1) {
    if (*(int *)(param_1 + 4) == 0) {
      param_3 = param_2 + -1;
    }
    else {
      param_3 = (*(int *)(param_1 + 8) - *(int *)(param_1 + 4) >> 2) + -1 + param_2;
    }
  }
  else if (iVar5 + param_2 <= param_3) {
    param_3 = iVar5 + param_2 + -1;
  }
  if (param_2 < iVar5) {
    if (iVar5 <= param_3) {
      param_3 = iVar5 + -1;
    }
    param_1 = (vector<char*,std::allocator<char*>_> *)param_2;
    local_8 = *(int *)(this + 0x80) < 1;
    uVar6 = 0;
    if (param_2 <= param_3) {
      iVar5 = local_10 + -1;
      local_10 = param_2 * 0x1c;
      do {
        if (0 < *(int *)(this + 0x80)) {
          if ((*(int *)(pvVar3 + 4) == 0) ||
             ((uint)(*(int *)(pvVar3 + 8) - *(int *)(pvVar3 + 4) >> 2) <= uVar6)) {
            _invalid_parameter_noinfo();
          }
          iVar1 = *(int *)(pvVar3 + 4);
          iVar2 = *(int *)(this + 0x8c);
          if ((*(int *)(iVar2 + 4) == 0) ||
             ((vector<char*,std::allocator<char*>_> *)
              ((*(int *)(iVar2 + 8) - *(int *)(iVar2 + 4)) / 0x1c) <= param_1)) {
            _invalid_parameter_noinfo();
          }
          bVar4 = std::operator==<char,std::char_traits<char>,std::allocator<char>_>
                            ((basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
                             (*(int *)(iVar2 + 4) + local_10),*(char **)(iVar1 + uVar6 * 4));
          local_8 = (bool)(local_8 | !bVar4);
        }
        if ((*(int *)(pvVar3 + 4) == 0) ||
           ((uint)(*(int *)(pvVar3 + 8) - *(int *)(pvVar3 + 4) >> 2) <= uVar6)) {
          _invalid_parameter_noinfo();
        }
        iVar1 = *(int *)(pvVar3 + 4);
        iVar2 = *(int *)(this + 0x8c);
        if ((*(int *)(iVar2 + 4) == 0) ||
           ((vector<char*,std::allocator<char*>_> *)
            ((*(int *)(iVar2 + 8) - *(int *)(iVar2 + 4)) / 0x1c) <= param_1)) {
          _invalid_parameter_noinfo();
        }
        std::basic_string<char,std::char_traits<char>,std::allocator<char>_>::operator=
                  ((basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
                   (*(int *)(iVar2 + 4) + local_10),*(char **)(iVar1 + uVar6 * 4));
        if ((int)uVar6 < iVar5) {
          uVar6 = uVar6 + 1;
        }
        local_10 = local_10 + 0x1c;
        param_1 = param_1 + 1;
      } while ((int)param_1 <= param_3);
    }
    DataField::fireHandlers((DataField *)this,local_8,param_2,param_3);
  }
  return;
}


// DataValue::setData @ 1000c410

/* public: virtual void __thiscall DataValue::setData(class std::basic_string<char,struct
   std::char_traits<char>,class std::allocator<char> > *,int) */

void __thiscall
DataValue::setData(DataValue *this,
                  basic_string<char,std::char_traits<char>,std::allocator<char>_> *param_1,
                  int param_2)

{
  void *this_00;
  int iVar1;
  bool bVar2;
  int iVar3;
  basic_string<char,std::char_traits<char>,std::allocator<char>_> *pbVar4;
  basic_string<char,std::char_traits<char>,std::allocator<char>_> *pbVar5;
  
                    /* 0xc410  467
                       ?setData@DataValue@@UAEXPAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z
                        */
  iVar1 = param_2;
  DataField::setData((DataField *)this,param_1,param_2);
  this_00 = *(void **)(this + 0x8c);
  iVar3 = 0;
  if (*(int *)((int)this_00 + 4) != 0) {
    iVar3 = (*(int *)((int)this_00 + 8) - *(int *)((int)this_00 + 4)) / 0x1c;
  }
  if (param_2 < iVar3) {
    *(undefined4 *)(this + 0x7c) = 1;
    param_2._0_1_ = true;
    if (0 < *(int *)(this + 0x80)) {
      pbVar5 = param_1;
      pbVar4 = (basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
               FUN_10009b70(this_00,iVar1);
      bVar2 = std::operator==<char,std::char_traits<char>,std::allocator<char>_>(pbVar4,pbVar5);
      param_2._0_1_ = !bVar2;
    }
    iVar3 = *(int *)(this + 0x8c);
    if ((*(int *)(iVar3 + 4) == 0) ||
       ((uint)((*(int *)(iVar3 + 8) - *(int *)(iVar3 + 4)) / 0x1c) <= (uint)iVar1)) {
      _invalid_parameter_noinfo();
    }
    std::basic_string<char,std::char_traits<char>,std::allocator<char>_>::operator=
              ((basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
               (*(int *)(iVar3 + 4) + iVar1 * 0x1c),
               (basic_string<char,struct_std::char_traits<char>,class_std::allocator<char>_> *)
               param_1);
    DataField::fireHandlers((DataField *)this,param_2._0_1_,iVar1,0);
  }
  return;
}


// DataField::DataField @ 1000cf90

/* public: __thiscall DataField::DataField(char *) */

DataField * __thiscall DataField::DataField(DataField *this,char *param_1)

{
  void *pvVar1;
  undefined4 uVar2;
  void *local_c;
  undefined1 *puStack_8;
  undefined4 local_4;
  
                    /* 0xcf90  25  ??0DataField@@QAE@PAD@Z */
  local_4 = 0xffffffff;
  puStack_8 = &LAB_10019806;
  local_c = ExceptionList;
  ExceptionList = &local_c;
  DataBaseType::DataBaseType((DataBaseType *)this,param_1);
  *(undefined ***)this = vftable;
  *(undefined4 *)(this + 0x84) = 0;
  *(undefined4 *)(this + 0x88) = 0;
  init();
  if (classType == (DataType *)0x0) {
    init();
  }
  *(DataType **)(this + 4) = classType;
  *(undefined4 *)(this + 0x6c) = 0;
  pvVar1 = operator_new(0xc);
  local_4 = 0;
  if (pvVar1 == (void *)0x0) {
    pvVar1 = (void *)0x0;
  }
  else {
    uVar2 = FUN_1000b1c0();
    *(undefined4 *)((int)pvVar1 + 4) = uVar2;
    *(undefined4 *)((int)pvVar1 + 8) = 0;
  }
  local_4 = 0xffffffff;
  *(void **)(this + 0x70) = pvVar1;
  *(undefined4 *)(this + 0x80) = 0;
  *(undefined4 *)(this + 0x74) = 0;
  pvVar1 = operator_new(0xc);
  local_4 = 1;
  if (pvVar1 == (void *)0x0) {
    pvVar1 = (void *)0x0;
  }
  else {
    uVar2 = FUN_1000b1c0();
    *(undefined4 *)((int)pvVar1 + 4) = uVar2;
    *(undefined4 *)((int)pvVar1 + 8) = 0;
  }
  *(void **)(this + 0x88) = pvVar1;
  *(undefined4 *)(this + 0x7c) = 0;
  ExceptionList = local_c;
  return this;
}


// DataField::removeSourceLink @ 1000d100

/* public: void __thiscall DataField::removeSourceLink(void) */

void __thiscall DataField::removeSourceLink(DataField *this)

{
  DataField *this_00;
  
                    /* 0xd100  437  ?removeSourceLink@DataField@@QAEXXZ */
  this_00 = *(DataField **)(this + 0x84);
  if (this_00 != (DataField *)0x0) {
    *(undefined4 *)(this + 0x84) = 0;
    removeTargetLink(this_00,this);
  }
  return;
}


// DataField::removeAllTargets @ 1000d120

/* public: void __thiscall DataField::removeAllTargets(void) */

void __thiscall DataField::removeAllTargets(DataField *this)

{
  int iVar1;
  int iVar2;
  int *piVar3;
  DataField *pDVar4;
  DataField *this_00;
  
                    /* 0xd120  430  ?removeAllTargets@DataField@@QAEXXZ */
  iVar1 = *(int *)(this + 0x88);
  if (iVar1 != 0) {
    iVar2 = *(int *)(iVar1 + 8);
    while (iVar2 != 0) {
      piVar3 = (int *)**(int **)(iVar1 + 4);
      if (piVar3 == *(int **)(iVar1 + 4)) {
        _invalid_parameter_noinfo();
      }
      pDVar4 = (DataField *)piVar3[2];
      if ((pDVar4 != (DataField *)0x0) &&
         (this_00 = *(DataField **)(pDVar4 + 0x84), this_00 != (DataField *)0x0)) {
        *(undefined4 *)(pDVar4 + 0x84) = 0;
        removeTargetLink(this_00,pDVar4);
      }
      iVar1 = *(int *)(this + 0x88);
      iVar2 = *(int *)(iVar1 + 8);
    }
  }
  return;
}


