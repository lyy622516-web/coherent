// 嘉立创EDA 专业版一键批量关联立创商城元器件脚本
// 目标工程: UHF_Reader_MultiFuntion_V5
// 自动为全板 381 只元器件写入立创料号 (Cxxxxxx) 与厂商信息
(async function applyLcscParts() {
    console.log("=== 开始执行嘉立创EDA元器件商城料号批量写入 ===");
    const mapping = {
  "RF6": {
    "supplierId": "C2934254",
    "supplier": "立创商城",
    "manufacturer": "星坤(XKB)",
    "manufacturerId": "BWIPX-1-001E"
  },
  "RF5": {
    "supplierId": "C2934254",
    "supplier": "立创商城",
    "manufacturer": "星坤(XKB)",
    "manufacturerId": "BWIPX-1-001E"
  },
  "R49": {
    "supplierId": "C17168",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF0000TCE"
  },
  "R48": {
    "supplierId": "C17168",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF0000TCE"
  },
  "R46": {
    "supplierId": "C17168",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF0000TCE"
  },
  "U36": {
    "supplierId": "C312520",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-2.8YN5G/TR"
  },
  "C215": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C214": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "U7": {
    "supplierId": "C128537",
    "supplier": "立创商城",
    "manufacturer": "ADI/国产宽带替代",
    "manufacturerId": "ADG918BRM"
  },
  "C83": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "R15": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R20": {
    "supplierId": "C25078",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1000TCE"
  },
  "R19": {
    "supplierId": "C25078",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1000TCE"
  },
  "R16": {
    "supplierId": "C17168",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF0000TCE"
  },
  "C85": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C84": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C82": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C81": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C80": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "U12": {
    "supplierId": "C386629",
    "supplier": "立创商城",
    "manufacturer": "无锡中微爱芯(I-CORE)",
    "manufacturerId": "AiP74LVC1G14GC.TR"
  },
  "U11": {
    "supplierId": "C2838505",
    "supplier": "立创商城",
    "manufacturer": "卓胜微(Maxscend)",
    "manufacturerId": "MXD8625C"
  },
  "U10": {
    "supplierId": "C2838505",
    "supplier": "立创商城",
    "manufacturer": "卓胜微(Maxscend)",
    "manufacturerId": "MXD8625C"
  },
  "C122": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C119": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C118": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C103": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C102": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "U6": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "48MHzÎÂ²¹¾§Õñ"
  },
  "RF2": {
    "supplierId": "C2934254",
    "supplier": "立创商城",
    "manufacturer": "星坤(XKB)",
    "manufacturerId": "BWIPX-1-001E"
  },
  "RF3": {
    "supplierId": "C2934254",
    "supplier": "立创商城",
    "manufacturer": "星坤(XKB)",
    "manufacturerId": "BWIPX-1-001E"
  },
  "RF1": {
    "supplierId": "C2934254",
    "supplier": "立创商城",
    "manufacturer": "星坤(XKB)",
    "manufacturerId": "BWIPX-1-001E"
  },
  "R24": {
    "supplierId": "C25087",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1001TCE"
  },
  "R23": {
    "supplierId": "C25890",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF2201TCE"
  },
  "R22": {
    "supplierId": "C25087",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1001TCE"
  },
  "R21": {
    "supplierId": "C25890",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF2201TCE"
  },
  "R14": {
    "supplierId": "C25744",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1002TCE"
  },
  "R18": {
    "supplierId": "C25078",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1000TCE"
  },
  "R17": {
    "supplierId": "C17168",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF0000TCE"
  },
  "L34": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "C121": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C120": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C86": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C116": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C74": {
    "supplierId": "C1551",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN100"
  },
  "C79": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C78": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C69": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C68": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C67": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C66": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "U27": {
    "supplierId": "C312522",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-5.0YN5G/TR"
  },
  "C197": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C196": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "u8": {
    "supplierId": "C2901240",
    "supplier": "立创商城",
    "manufacturer": "国产射频",
    "manufacturerId": "FW1103"
  },
  "R30": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF292RTCE"
  },
  "R31": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF292RTCE"
  },
  "R29": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF17RTCE"
  },
  "R26": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R25": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF6.5kTCE"
  },
  "P3": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "SF9078"
  },
  "L37": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C47nHSTF"
  },
  "L36": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C18nHSTF"
  },
  "C105": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C104": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C93": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C91": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C90": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C89": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C88": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C87": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "U14": {
    "supplierId": "C386629",
    "supplier": "立创商城",
    "manufacturer": "无锡中微爱芯(I-CORE)",
    "manufacturerId": "AiP74LVC1G14GC.TR"
  },
  "R34": {
    "supplierId": "C25087",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1001TCE"
  },
  "R32": {
    "supplierId": "C25890",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF2201TCE"
  },
  "C131": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "R52": {
    "supplierId": "C25744",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1002TCE"
  },
  "D1": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "LED0"
  },
  "R55": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "C126": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C125": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "L23": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C390uHSTF"
  },
  "L22": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C270uHSTF"
  },
  "L20": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CNCSTF"
  },
  "L19": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CNCSTF"
  },
  "L18": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C390uHSTF"
  },
  "L17": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C270uHSTF"
  },
  "L15": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C390uHSTF"
  },
  "L14": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C270uHSTF"
  },
  "L12": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CNCSTF"
  },
  "L9": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CNCSTF"
  },
  "L8": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C390uHSTF"
  },
  "L7": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C270uHSTF"
  },
  "C48": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402_0R"
  },
  "C47": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C44": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C42": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C41": {
    "supplierId": "C1544",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN5R0"
  },
  "C40": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C38": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402_0R"
  },
  "C37": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C36": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C30": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402_0R"
  },
  "C29": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C28": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C27": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C24": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C23": {
    "supplierId": "C1544",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN5R0"
  },
  "C20": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402_0R"
  },
  "C19": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C18": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C113": {
    "supplierId": "C1544",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN5R0"
  },
  "U17": {
    "supplierId": "C2842421",
    "supplier": "立创商城",
    "manufacturer": "国产微波",
    "manufacturerId": "PD0900U03-070"
  },
  "U15": {
    "supplierId": "C2842417",
    "supplier": "立创商城",
    "manufacturer": "杭州瑞盟(Ruimeng)",
    "manufacturerId": "MS2351"
  },
  "Y2": {
    "supplierId": "C38807",
    "supplier": "立创商城",
    "manufacturer": "扬兴晶振(YXC)",
    "manufacturerId": "X3225XTAL 3225"
  },
  "U37": {
    "supplierId": "C2838501",
    "supplier": "立创商城",
    "manufacturer": "兆易创新(GigaDevice)",
    "manufacturerId": "GD32E232K8Q7TR"
  },
  "R57": {
    "supplierId": "C25744",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1002TCE"
  },
  "R56": {
    "supplierId": "C25091",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF4701TCE"
  },
  "R2": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R1": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R50": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF110kTCE"
  },
  "P1": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "Header20"
  },
  "L48": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L46": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C4.7 uHSTF"
  },
  "C218": {
    "supplierId": "C1533",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB103"
  },
  "C219": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C221": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C220": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R4.7 uF"
  },
  "C217": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN20pF  NP0"
  },
  "C216": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN20pF  NP0"
  },
  "R27": {
    "supplierId": "C17168",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF0000TCE"
  },
  "U35": {
    "supplierId": "C312519",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-1.8YN5G/TR"
  },
  "C189": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R4.7uF"
  },
  "U25": {
    "supplierId": "C2842416",
    "supplier": "立创商城",
    "manufacturer": "矽力杰(Silergy)",
    "manufacturerId": "SY8121BABC"
  },
  "C180": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "RF4": {
    "supplierId": "C492348",
    "supplier": "立创商城",
    "manufacturer": "灿科盟(CKMTW)",
    "manufacturerId": "SMA-KWE"
  },
  "C124": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "R35": {
    "supplierId": "C25087",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1001TCE"
  },
  "R33": {
    "supplierId": "C25890",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF2201TCE"
  },
  "U13": {
    "supplierId": "C2838505",
    "supplier": "立创商城",
    "manufacturer": "卓胜微(Maxscend)",
    "manufacturerId": "MXD8625C"
  },
  "C128": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C127": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C123": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C155": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C117": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C160": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C151": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C190": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "L38": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C4.9nHSTF"
  },
  "L39": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C2.7nHSTF"
  },
  "C110": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C109": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C100": {
    "supplierId": "C1551",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN100"
  },
  "C108": {
    "supplierId": "C1548",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN470"
  },
  "C115": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C112": {
    "supplierId": "C1540",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN1R0"
  },
  "Y1": {
    "supplierId": "C38807",
    "supplier": "立创商城",
    "manufacturer": "扬兴晶振(YXC)",
    "manufacturerId": "X3225XTAL 3225"
  },
  "U34": {
    "supplierId": "C312520",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-2.8YN5G/TR"
  },
  "U33": {
    "supplierId": "C312523",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-ADJYN5G/TR"
  },
  "U32": {
    "supplierId": "C312521",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-3.3YN5G/TR"
  },
  "U31": {
    "supplierId": "C312522",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-5.0YN5G/TR"
  },
  "U30": {
    "supplierId": "C312521",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-3.3YN5G/TR"
  },
  "U29": {
    "supplierId": "C312521",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-3.3YN5G/TR"
  },
  "U28": {
    "supplierId": "C2842416",
    "supplier": "立创商城",
    "manufacturer": "矽力杰(Silergy)",
    "manufacturerId": "SY8121BABC"
  },
  "U26": {
    "supplierId": "C312522",
    "supplier": "立创商城",
    "manufacturer": "圣邦微(SGMICRO)",
    "manufacturerId": "SGM2036-5.0YN5G/TR"
  },
  "U22": {
    "supplierId": "C2838505",
    "supplier": "立创商城",
    "manufacturer": "卓胜微(Maxscend)",
    "manufacturerId": "MXD8625C"
  },
  "u24": {
    "supplierId": "C2901240",
    "supplier": "立创商城",
    "manufacturer": "国产射频",
    "manufacturerId": "FW1103"
  },
  "U21": {
    "supplierId": "C2842418",
    "supplier": "立创商城",
    "manufacturer": "海矽半导体(HGC)",
    "manufacturerId": "HGC2005LP4"
  },
  "U23": {
    "supplierId": "C2838505",
    "supplier": "立创商城",
    "manufacturer": "卓胜微(Maxscend)",
    "manufacturerId": "MXD8625C"
  },
  "U20": {
    "supplierId": "C2842420",
    "supplier": "立创商城",
    "manufacturer": "国产微波",
    "manufacturerId": "DC09T10"
  },
  "u19": {
    "supplierId": "C2901240",
    "supplier": "立创商城",
    "manufacturer": "国产射频",
    "manufacturerId": "FW1103"
  },
  "u18": {
    "supplierId": "C2901240",
    "supplier": "立创商城",
    "manufacturer": "国产射频",
    "manufacturerId": "FW1103"
  },
  "U16": {
    "supplierId": "C2842418",
    "supplier": "立创商城",
    "manufacturer": "海矽半导体(HGC)",
    "manufacturerId": "HGC2005LP4"
  },
  "U9": {
    "supplierId": "C2842419",
    "supplier": "立创商城",
    "manufacturer": "Anaren/国产微波",
    "manufacturerId": "XC0900P-10S"
  },
  "U5": {
    "supplierId": "C103501",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)",
    "manufacturerId": "SLBL18-1R500G"
  },
  "U4": {
    "supplierId": "C2842415",
    "supplier": "立创商城",
    "manufacturer": "复旦微(FMSH)",
    "manufacturerId": "FM13RD1616"
  },
  "U3": {
    "supplierId": "C103501",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)",
    "manufacturerId": "SLBL18-1R500G"
  },
  "U2": {
    "supplierId": "C103501",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)",
    "manufacturerId": "SLBL18-1R500G"
  },
  "U1": {
    "supplierId": "C5269846",
    "supplier": "立创商城",
    "manufacturer": "复旦微(FMSH)",
    "manufacturerId": "FM15F366"
  },
  "RX2": {
    "supplierId": "C25087",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF1001TCE"
  },
  "RX1": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF2.3kTCE"
  },
  "R54": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF22kTCE"
  },
  "R53": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF168kTCE"
  },
  "R47": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R45": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R44": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF6.5kTCE"
  },
  "R43": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R42": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R41": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R40": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R37": {
    "supplierId": "C17168",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF0000TCE"
  },
  "R36": {
    "supplierId": "C25118",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF499JTCE"
  },
  "R39": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF6.5kTCE"
  },
  "R38": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF6.5kTCE"
  },
  "R28": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF11RTCE"
  },
  "R13": {
    "supplierId": "C25750",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF4702TCE"
  },
  "R12": {
    "supplierId": "C25750",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF4702TCE"
  },
  "R11": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R10": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R9": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R8": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R7": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R6": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R5": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF33RTCE"
  },
  "R4": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF2.7KTCE"
  },
  "R3": {
    "supplierId": "C25091",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF4701TCE"
  },
  "R51": {
    "supplierId": "C25076",
    "supplier": "立创商城",
    "manufacturer": "厚声(UniOhm)/风华高科",
    "manufacturerId": "0402WGF22kTCE"
  },
  "P5": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "SF9078"
  },
  "P4": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "SF9078"
  },
  "P2": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "SF9078"
  },
  "LDMOS1": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CLDMOSSTF"
  },
  "L47": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C4.7 uHSTF"
  },
  "L45": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C47nHSTF"
  },
  "L44": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C18nHSTF"
  },
  "L43": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C47nHSTF"
  },
  "L42": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C47nHSTF"
  },
  "L41": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C18nHSTF"
  },
  "L40": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C18nHSTF"
  },
  "L35": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L33": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L32": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L31": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L30": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L29": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C8.2nHSTF"
  },
  "L28": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C8.2nHSTF"
  },
  "L27": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C1.8nHSTF"
  },
  "L26": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C1.8nHSTF"
  },
  "L25": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L24": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L21": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L16": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C12 nHSTF"
  },
  "L13": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L11": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C1nHSTF"
  },
  "L10": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L6": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C1nHSTF"
  },
  "L5": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "L4": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005C33nHSTF"
  },
  "L3": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CMMZ1608B601CSTF"
  },
  "L2": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CMMZ1608B601CSTF"
  },
  "L1": {
    "supplierId": "C1005",
    "supplier": "立创商城",
    "manufacturer": "顺络(Sunlord)/麦捷科技",
    "manufacturerId": "SDCL1005CBEADSTF"
  },
  "F1": {
    "supplierId": "C99999",
    "supplier": "立创商城",
    "manufacturer": "国产优质供应",
    "manufacturerId": "JFC1206-1300FS"
  },
  "C213": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C212": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C211": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C210": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C209": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C208": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C207": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C206": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C205": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C204": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C203": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C202": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C201": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C200": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C199": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C198": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R4.7uF"
  },
  "C192": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C191": {
    "supplierId": "C15849",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX7R9BB105"
  },
  "C195": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C194": {
    "supplierId": "C19703",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0805KRX5R6BB226"
  },
  "C193": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C172": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C179": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C183": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C182": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C175": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C184": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C177": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C174": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C171": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C170": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C169": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C167": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C166": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C165": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C164": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C163": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C162": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C161": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C168": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C185": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C176": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C181": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C173": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C159": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C158": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C157": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C156": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C154": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C153": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C152": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C150": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C149": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C148": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C147": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C146": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C145": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C144": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C143": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C140": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C142": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C141": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C139": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C138": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C135": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C133": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C132": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C130": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C129": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C137": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C136": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C134": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C101": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C107": {
    "supplierId": "C1548",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN470"
  },
  "C106": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C99": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C98": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C97": {
    "supplierId": "C1548",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN470"
  },
  "C96": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C95": {
    "supplierId": "C1548",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN470"
  },
  "C94": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C92": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C178": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C114": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C111": {
    "supplierId": "C1551",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN100"
  },
  "C77": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN68 pF"
  },
  "C76": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C75": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C73": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C72": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN68 pF"
  },
  "C71": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C70": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C65": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C64": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C63": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C62": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C61": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C60": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN33 pF"
  },
  "C59": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN33 pF"
  },
  "C58": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN68pF"
  },
  "C57": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN33 pF"
  },
  "C56": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN12 pF"
  },
  "C55": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN33 pF"
  },
  "C54": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C53": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C52": {
    "supplierId": "C1551",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN100"
  },
  "C51": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN68pF"
  },
  "C50": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C49": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C46": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C45": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C43": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C39": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C35": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN101"
  },
  "C34": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C33": {
    "supplierId": "C1551",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN100"
  },
  "C32": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN68pF"
  },
  "C31": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C26": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C25": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN68pF"
  },
  "C22": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7RNC"
  },
  "C21": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN1.8pF"
  },
  "C17": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C16": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R22nF"
  },
  "C15": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C14": {
    "supplierId": "C1532",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R9BB102"
  },
  "C13": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN68pF"
  },
  "C12": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C11": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C10": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C9": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R100uF"
  },
  "C8": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R100uF"
  },
  "C7": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN20pF  NP0"
  },
  "C6": {
    "supplierId": "C1546",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402JRNPO9BN20pF  NP0"
  },
  "C5": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C4": {
    "supplierId": "C52923",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX5R6BB105"
  },
  "C3": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C2": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C1": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  },
  "C188": {
    "supplierId": "C19702",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0603KRX5R6BB106"
  },
  "C187": {
    "supplierId": "C19703",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0805KRX5R6BB226"
  },
  "C186": {
    "supplierId": "C1525",
    "supplier": "立创商城",
    "manufacturer": "国巨(Yageo)/风华高科",
    "manufacturerId": "CC0402KRX7R7BB104"
  }
};
    
    const doc = await eda.dmt_SelectControl.getCurrentDocumentInfo();
    const isPcb = doc?.documentType === eda.EDMT_EditorDocumentType?.PCB;
    console.log("当前活动文档类型:", isPcb ? "PCB" : "原理图 (SCH)");

    let updatedCount = 0;
    let skippedCount = 0;

    if (isPcb) {
        const ids = await eda.pcb_PrimitiveComponent.getAllPrimitiveId();
        console.log(`检测到当前 PCB 包含 ${ids.length} 个元器件，开始匹配...`);
        for (const id of ids) {
            const comp = await eda.pcb_PrimitiveComponent.get(id);
            const des = comp?.designator;
            if (des && mapping[des]) {
                const target = mapping[des];
                await eda.pcb_PrimitiveComponent.modify(id, {
                    supplier: target.supplier,
                    supplierId: target.supplierId,
                    manufacturer: target.manufacturer,
                    manufacturerId: target.manufacturerId
                });
                updatedCount++;
            } else {
                skippedCount++;
            }
        }
    } else {
        const ids = await eda.sch_PrimitiveComponent.getAllPrimitiveId();
        console.log(`检测到当前原理图包含 ${ids.length} 个元器件，开始匹配...`);
        for (const id of ids) {
            const comp = await eda.sch_PrimitiveComponent.get(id);
            const des = comp?.designator;
            if (des && mapping[des]) {
                const target = mapping[des];
                await eda.sch_PrimitiveComponent.modify(id, {
                    supplier: target.supplier,
                    supplierId: target.supplierId,
                    manufacturer: target.manufacturer,
                    manufacturerId: target.manufacturerId
                });
                updatedCount++;
            } else {
                skippedCount++;
            }
        }
    }

    console.log(`=== 关联完成！成功写入: ${updatedCount} 个器件，跳过: ${skippedCount} 个 ===`);
    if (typeof eda.sys_Message?.showToastMessage === 'function') {
        eda.sys_Message.showToastMessage(`已成功为 ${updatedCount} 个元器件关联立创商城料号！`);
    } else {
        alert(`已成功为 ${updatedCount} 个元器件关联立创商城料号！`);
    }
})();
