// DataValue::setData @ 1000c4e0

/* public: virtual void __thiscall DataValue::setData(char *,int) */

void __thiscall DataValue::setData(DataValue *this,char *param_1,int param_2)

{
  void *this_00;
  int iVar1;
  bool bVar2;
  int iVar3;
  basic_string<char,std::char_traits<char>,std::allocator<char>_> *pbVar4;
  char *pcVar5;
  
                    /* 0xc4e0  466  ?setData@DataValue@@UAEXPADH@Z */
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
      pcVar5 = param_1;
      pbVar4 = (basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
               FUN_10009b70(this_00,iVar1);
      bVar2 = std::operator==<char,std::char_traits<char>,std::allocator<char>_>(pbVar4,pcVar5);
      param_2._0_1_ = !bVar2;
    }
    iVar3 = *(int *)(this + 0x8c);
    if ((*(int *)(iVar3 + 4) == 0) ||
       ((uint)((*(int *)(iVar3 + 8) - *(int *)(iVar3 + 4)) / 0x1c) <= (uint)iVar1)) {
      _invalid_parameter_noinfo();
    }
    std::basic_string<char,std::char_traits<char>,std::allocator<char>_>::operator=
              ((basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
               (*(int *)(iVar3 + 4) + iVar1 * 0x1c),param_1);
    DataField::fireHandlers((DataField *)this,param_2._0_1_,iVar1,0);
  }
  return;
}


// DataField::setData @ 1000bb90

/* public: virtual void __thiscall DataField::setData(class std::basic_string<char,struct
   std::char_traits<char>,class std::allocator<char> > *,int) */

void __thiscall
DataField::setData(DataField *this,
                  basic_string<char,std::char_traits<char>,std::allocator<char>_> *param_1,
                  int param_2)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  
                    /* 0xbb90  455
                       ?setData@DataField@@UAEXPAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z
                        */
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
        (**(code **)(*(int *)puVar3[2] + 0x28))(param_1,param_2);
      }
      if (puVar3 == *(undefined4 **)(iVar1 + 4)) {
        _invalid_parameter_noinfo();
      }
      puVar3 = (undefined4 *)*puVar3;
    }
  }
  return;
}


// DataField::registerHandler @ 1000dba0

/* WARNING: Removing unreachable block (ram,0x1000dbd5) */
/* public: void __thiscall DataField::registerHandler(class DataHandler *) */

void __thiscall DataField::registerHandler(DataField *this,DataHandler *param_1)

{
  undefined4 *puVar1;
  void *this_00;
  code *pcVar2;
  int iVar3;
  undefined4 *puVar4;
  int local_8;
  undefined4 local_4;
  
                    /* 0xdba0  423  ?registerHandler@DataField@@QAEXPAVDataHandler@@@Z */
  iVar3 = *(int *)(this + 0x70);
  local_4 = (undefined4 *)**(undefined4 **)(iVar3 + 4);
  for (puVar4 = local_4;
      (puVar4 != *(undefined4 **)(iVar3 + 4) && ((DataHandler *)puVar4[2] != param_1));
      puVar4 = (undefined4 *)*puVar4) {
  }
  puVar1 = *(undefined4 **)(*(int *)(this + 0x70) + 4);
  if ((iVar3 == 0) || (iVar3 != *(int *)(this + 0x70))) {
    _invalid_parameter_noinfo();
  }
  if (puVar4 == puVar1) {
    if (param_1 == (DataHandler *)0xcdcdcdcd) {
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    this_00 = *(void **)(this + 0x70);
    FUN_1000cb20(this_00,&local_8,(int)this_00,*(int *)((int)this_00 + 4),&param_1);
    iVar3 = (**(code **)(*(int *)this + 0x14))();
    if (iVar3 == 1) {
      fireHandlers(this,true);
    }
    else {
      fireHandlers(this,true,0,iVar3 + -1);
    }
  }
  *(DataField **)(param_1 + 0x6c) = this;
  countNotifyOnValueChange(this);
  return;
}


// DataField::unregisterHandler @ 1000dc60

/* WARNING: Removing unreachable block (ram,0x1000dc95) */
/* public: void __thiscall DataField::unregisterHandler(class DataHandler *) */

void __thiscall DataField::unregisterHandler(DataField *this,DataHandler *param_1)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  
                    /* 0xdc60  534  ?unregisterHandler@DataField@@QAEXPAVDataHandler@@@Z */
  iVar1 = *(int *)(this + 0x70);
  for (puVar3 = (undefined4 *)**(undefined4 **)(iVar1 + 4);
      (puVar3 != *(undefined4 **)(iVar1 + 4) && ((DataHandler *)puVar3[2] != param_1));
      puVar3 = (undefined4 *)*puVar3) {
  }
  puVar2 = *(undefined4 **)(*(int *)(this + 0x70) + 4);
  if ((iVar1 == 0) || (iVar1 != *(int *)(this + 0x70))) {
    _invalid_parameter_noinfo();
  }
  if (puVar3 != puVar2) {
    FUN_1000bf30(*(void **)(this + 0x70),(int *)&param_1);
    *(undefined4 *)(param_1 + 0x6c) = 0;
  }
  countNotifyOnValueChange(this);
  return;
}


// DataValue::setSize @ 10011060

/* public: virtual void __thiscall DataValue::setSize(int) */

void __thiscall DataValue::setSize(DataValue *this,int param_1)

{
  void *this_00;
  int iVar1;
  basic_string<char,std::char_traits<char>,std::allocator<char>_> abStack_24 [28];
  
                    /* 0x11060  520  ?setSize@DataValue@@UAEXH@Z */
  this_00 = *(void **)(this + 0x8c);
  iVar1 = 0;
  if (*(int *)((int)this_00 + 4) != 0) {
    iVar1 = (*(int *)((int)this_00 + 8) - *(int *)((int)this_00 + 4)) / 0x1c;
  }
  if (iVar1 <= param_1) {
    std::basic_string<char,std::char_traits<char>,std::allocator<char>_>::
    basic_string<char,std::char_traits<char>,std::allocator<char>_>(abStack_24);
    FUN_1000f2f0(this_00,param_1);
  }
  return;
}


// DataValue::DataValue @ 10011ec0

/* public: __thiscall DataValue::DataValue(char *) */

DataValue * __thiscall DataValue::DataValue(DataValue *this,char *param_1)

{
  int iVar1;
  int iVar2;
  void *this_00;
  int iVar3;
  basic_string<char,std::char_traits<char>,std::allocator<char>_> abStack_40 [20];
  undefined4 uStack_2c;
  void *local_c;
  undefined1 *puStack_8;
  uint local_4;
  
                    /* 0x11ec0  42  ??0DataValue@@QAE@PAD@Z */
  local_4 = 0xffffffff;
  puStack_8 = &LAB_10019ca3;
  local_c = ExceptionList;
  ExceptionList = &local_c;
  uStack_2c = 0x10011ef6;
  DataField::DataField((DataField *)this,param_1);
  local_4 = 0;
  *(undefined ***)this = vftable;
  init();
  if (classType == (DataType *)0x0) {
    init();
  }
  *(DataType **)(this + 4) = classType;
  uStack_2c = 0x10011f24;
  this_00 = operator_new(0x10);
  if (this_00 == (void *)0x0) {
    this_00 = (void *)0x0;
  }
  else {
    *(undefined4 *)((int)this_00 + 4) = 0;
    *(undefined4 *)((int)this_00 + 8) = 0;
    *(undefined4 *)((int)this_00 + 0xc) = 0;
  }
  *(void **)(this + 0x8c) = this_00;
  local_4 = local_4 & 0xffffff00;
  if ((*(int *)((int)this_00 + 4) == 0) ||
     ((*(int *)((int)this_00 + 8) - *(int *)((int)this_00 + 4)) / 0x1c < 2)) {
    std::basic_string<char,std::char_traits<char>,std::allocator<char>_>::
    basic_string<char,std::char_traits<char>,std::allocator<char>_>(abStack_40);
    FUN_1000f2f0(this_00,1);
  }
  iVar1 = *(int *)(this + 0x8c);
  if ((*(int *)(iVar1 + 4) == 0) ||
     (iVar3 = *(int *)(iVar1 + 8) - *(int *)(iVar1 + 4), iVar2 = iVar3 >> 0x1f,
     iVar3 / 0x1c + iVar2 == iVar2)) {
    _invalid_parameter_noinfo();
  }
  uStack_2c = 0x10011fbb;
  std::basic_string<char,std::char_traits<char>,std::allocator<char>_>::operator=
            (*(basic_string<char,std::char_traits<char>,std::allocator<char>_> **)(iVar1 + 4)," ");
  *(undefined4 *)(this + 0x7c) = 0;
  ExceptionList = local_c;
  return this;
}


// DataHandler::setNotifyOnValueChange @ 10003290

/* public: void __thiscall DataHandler::setNotifyOnValueChange(int) */

void __thiscall DataHandler::setNotifyOnValueChange(DataHandler *this,int param_1)

{
                    /* 0x3290  502  ?setNotifyOnValueChange@DataHandler@@QAEXH@Z */
  *(int *)(this + 0x70) = param_1;
  return;
}


// DataHandler::onChange @ 100133b0

/* public: virtual void __thiscall DataHandler::onChange(class DataField &,bool) */

void __thiscall DataHandler::onChange(DataHandler *this,DataField *param_1,bool param_2)

{
                    /* 0x133b0  388  ?onChange@DataHandler@@UAEXAAVDataField@@_N@Z
                       0x133b0  391  ?onDataChange@IDataHandler@@UAEXPAD0@Z
                       0x133b0  393  ?onDataChange@vizDataHandler@@UAEXPAD0@Z
                       0x133b0  403  ?onTypeChange@DataHandler@@UAEXAAVDataField@@PAD@Z
                       0x133b0  404  ?onTypeChange@IDataHandler@@UAEXPAD0@Z
                       0x133b0  409  ?parse@DataNode@@UAEXPAD0@Z
                       0x133b0  434  ?removeField@DataNode@@UAEXPADH@Z
                       0x133b0  450  ?setData@DataArray@@UAEXPADH@Z
                       0x133b0  451
                       ?setData@DataArray@@UAEXPAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z
                       0x133b0  458  ?setData@DataNode@@UAEXPADH@Z
                       0x133b0  459
                       ?setData@DataNode@@UAEXPAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z
                       0x133b0  462  ?setData@DataStructure@@UAEXPADH@Z
                       0x133b0  463
                       ?setData@DataStructure@@UAEXPAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z
                       0x133b0  530
                       ?syncChildren@vizDataStructureHandler@@UAEXPAVvizDataHandler@@AAV?$vector@HV?$allocator@H@std@@@std@@@Z
                        */
  return;
}


// IDataHandler::refresh @ 100134e0

/* public: void __thiscall IDataHandler::refresh(void) */

void __thiscall IDataHandler::refresh(IDataHandler *this)

{
                    /* 0x134e0  420  ?refresh@IDataHandler@@QAEXXZ */
  if (*(int *)(this + 4) != 0) {
    FUN_100136f0(*(int *)(this + 4));
    return;
  }
  return;
}


// vizDataHandler::sync @ 10016cc0

/* public: void __thiscall vizDataHandler::sync(void) */

void __thiscall vizDataHandler::sync(vizDataHandler *this)

{
  IDataHandler *pIVar1;
  DataField *pDVar2;
  int iVar3;
  DataField *this_00;
  char *pcVar4;
  DataHandler *pDVar5;
  IDataHandler *this_01;
  int local_7e0;
  IDataHandler *local_7dc;
  int iStack_7d8;
  char local_7d4 [1000];
  char local_3ec [1000];
  uint local_4;
  
                    /* 0x16cc0  529  ?sync@vizDataHandler@@QAEXXZ */
  local_4 = DAT_100284bc ^ (uint)&local_7e0;
  pIVar1 = *(IDataHandler **)(this + 0x30);
  if (pIVar1 != (IDataHandler *)0x0) {
    local_7e0 = *(int *)(this + 0x34);
    local_7dc = pIVar1;
    pDVar2 = IDataHandler::getField((IDataHandler *)this);
    if (pDVar2 != (DataField *)0x0) {
      strcpy_s(local_7d4,1000,(char *)(pDVar2 + 8));
      this_01 = local_7dc;
      while (local_7dc = this_01, pIVar1 != (IDataHandler *)0x0) {
        pDVar2 = IDataHandler::getField(this_01);
        if (pDVar2 != (DataField *)0x0) {
          if (DataArray::classType == (DataType *)0x0) {
            DataArray::init();
          }
          iVar3 = DataType::isDerivedFrom(*(DataType **)(pDVar2 + 4),DataArray::classType);
          if (iVar3 == 0) {
            sprintf_s(local_3ec,1000,"%s/%s",pDVar2 + 8,local_7d4);
          }
          else {
            iStack_7d8 = (**(code **)(*(int *)pDVar2 + 0x14))();
            iVar3 = 0;
            if (0 < iStack_7d8) {
              do {
                if ((iVar3 != local_7e0) &&
                   (this_00 = (DataField *)(**(code **)(*(int *)pDVar2 + 0x4c))(local_7d4,iVar3,1),
                   this_00 != (DataField *)0x0)) {
                  pcVar4 = (char *)(**(code **)(*(int *)this + 4))();
                  pDVar5 = DataField::getHandlerByName(this_00,pcVar4);
                  if ((pDVar5 != (DataHandler *)0x0) && (*(int **)(pDVar5 + 0xdc) != (int *)0x0)) {
                    (**(code **)(**(int **)(pDVar5 + 0xdc) + 100))(this);
                  }
                }
                iVar3 = iVar3 + 1;
                this_01 = local_7dc;
              } while (iVar3 < iStack_7d8);
            }
            sprintf_s(local_3ec,1000,"%s[%d]/%s",pDVar2 + 8,local_7e0,local_7d4);
          }
        }
        local_7e0 = *(int *)(this_01 + 0x34);
        pIVar1 = *(IDataHandler **)(this_01 + 0x30);
        local_7dc = pIVar1;
        strcpy_s(local_7d4,1000,local_3ec);
        this_01 = local_7dc;
      }
    }
  }
  __security_check_cookie(local_4 ^ (uint)&local_7e0);
  return;
}


