#include "AIVehType_HttpServer.h"
#include "AIVehTypeMng.h"
#include "Log_Message.h"
#include "Get_Time.h"
#include "convert.h"
#include "Cmd_Handler.h"
#include <Poco/Base64Decoder.h>
#include <Poco/Base64Encoder.h>
#include <Poco/Exception.h>
#include <Poco/Timestamp.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using std::string;

extern int g_select_mode;
// 响应参数结构体
Response_Info info;

AIVT_RequestHandLer::AIVT_RequestHandLer()
{
    m_pregBuff = new char[BUFLEN];
    //插入键值对，在容器中用键查找值，实现转换
    qmColorNo.insert(std::pair<int, string>(0, "其它"));
    qmColorNo.insert(std::pair<int, string>(1, "黑"));
    qmColorNo.insert(std::pair<int, string>(2, "白"));
    qmColorNo.insert(std::pair<int, string>(3, "蓝"));
    qmColorNo.insert(std::pair<int, string>(4, "黄"));
    qmColorNo.insert(std::pair<int, string>(5, "绿"));
    qmColorNo.insert(std::pair<int, string>(6, "黄绿"));

    qmVehTypeNo.insert(std::pair<string, string>("客一", "1"));
    qmVehTypeNo.insert(std::pair<string, string>("客二", "2"));
    qmVehTypeNo.insert(std::pair<string, string>("客三", "3"));
    qmVehTypeNo.insert(std::pair<string, string>("客四", "4"));
    qmVehTypeNo.insert(std::pair<string, string>("货一", "11"));
    qmVehTypeNo.insert(std::pair<string, string>("货二", "12"));
    qmVehTypeNo.insert(std::pair<string, string>("货三", "13"));
    qmVehTypeNo.insert(std::pair<string, string>("货四", "14"));
    qmVehTypeNo.insert(std::pair<string, string>("货五", "15"));
    qmVehTypeNo.insert(std::pair<string, string>("货六", "16"));
    qmVehTypeNo.insert(std::pair<string, string>("专一", "21"));
    qmVehTypeNo.insert(std::pair<string, string>("专二", "22"));
    qmVehTypeNo.insert(std::pair<string, string>("专三", "23"));
    qmVehTypeNo.insert(std::pair<string, string>("专四", "24"));
    qmVehTypeNo.insert(std::pair<string, string>("专五", "25"));
    qmVehTypeNo.insert(std::pair<string, string>("专六", "26"));

}

void AIVT_RequestHandLer::handleRequest(HTTPServerRequest &request, HTTPServerResponse &response)
{
    // string data(std::istreambuf_iterator<char>(request.stream()));
    std::istreambuf_iterator<char> eos;
    std::string data(std::istreambuf_iterator<char>(request.stream()), eos);
    //std::cout<<"request data:"<<data<<std::endl;
    // std::cout << "URL:" << request.getURI() << std::endl;
    //log_message(INFO,"VehType URL:%s",request.getURI().c_str());
    // memset(m_pregBuff, 0, BUFLEN);
    // std::cout << "m_pregBuff:" << m_pregBuff << std::endl;
    if (request.getURI() == "/RegResult") {
        handleRegResult(data);
    } else if (request.getURI() == "/HeartBeat") {
        handleHeartBeat(data);
    } else if (request.getURI() == "/VehVideo") {
        handleVideoResult(data);
    }

    response.setStatus(Poco::Net::HTTPResponse::HTTP_OK);
    response.setChunkedTransferEncoding(true);                 // 设置分组传输编码
    response.setContentType("application/json;charset=UTF-8"); // 设置内容类型
    response.send();
}

void AIVT_RequestHandLer::handleRegResult(std::string &data)
{
    Poco::JSON::Parser jsonParser;
    log_message(INFO,"handleRegResult:");
    Poco::JSON::Object::Ptr object = jsonParser.parse(data).extract<Poco::JSON::Object::Ptr>();
    // Poco::Dynamic::Var datapParams = object->get("params");
    // Poco::JSON::Object::Ptr objParams = datapParams.extract<Poco::JSON::Object::Ptr>();

    uint8_t dataRelayFlag = 0;
    //车头车牌号码
    if (object->get("plateNo").isString()) {
        info.vehPlate = object->get("plateNo").toString();
        dataRelayFlag |= 0x01;
        // std::cout << "info.vehPlate:" << info.vehPlate << std::endl;
        log_message(INFO,"info.vehPlate:%s",info.vehPlate.c_str());
    }

    // 车头车牌颜色
    if (object->get("plateColor").isString()) {
        string sColorNo = object->get("plateColor").toString();
        int nColorNo = atoi(sColorNo.c_str());
        if (qmColorNo.find(nColorNo) != qmColorNo.end()) {
            info.vehPlateColor = qmColorNo[nColorNo];
        } else {
            info.vehPlateColor = "未知";
        }
        dataRelayFlag |= 0x02;
        // std::cout << "info.vehPlateColor:" << info.vehPlateColor << std::endl;
        log_message(INFO,"info.vehPlateColor:%s",info.vehPlateColor.c_str());
    }

    // 收费车型
    if (object->get("vehicleType").isString()) {
        string sVehicleType = object->get("vehicleType").toString();
        // char buf[8] = {0};
        // charset_convert_UTF8_TO_GBK((char *)sVehicleType.c_str(), strlen(sVehicleType.c_str()), buf, 8);
        //std::cout << "sVehicleType:" << sVehicleType << std::endl;
        if (qmVehTypeNo.find(sVehicleType) != qmVehTypeNo.end()) {
            info.vehType = qmVehTypeNo[sVehicleType];
        } else {
            info.vehType = "0"; //未知车型
        }
        dataRelayFlag |= 0x04;
        // std::cout << "info.vehType:" << info.vehType << std::endl;
        log_message(INFO,"info.vehType:%s",info.vehType.c_str());
    }

    char timeBuf[32] = {0};
    time_t RealTime = 0;
    // 检测时间
    if (object->get("sendStamp").isString()) {
        RealTime = stol(object->get("sendStamp").toString()) / 1000;
        // cout << RealTime << endl;
        UnixToChrTime(RealTime, timeBuf);
        info.checkTime = string(timeBuf);
        // std::cout << "info.checkTime:" << info.checkTime << std::endl;
    }
    //保存检测时间，用于判断是否删除
    info.nDelTime = RealTime;

    // // 是否有车头图像
    // if (object->get("headImgBase64").isString()) {
    //     info.headPic = object->get("headImgBase64").toString();
    //     // std::cout<<"info.headPic length:"<< info.headPic.size()<<std::endl;
    //     log_message(INFO,"info.headPic length:%d",info.headPic.size());

    // }

    // // 是否有车牌彩图
    // if (object->get("plateImgBase64").isString()) {
    //     info.platePic = object->get("plateImgBase64").toString();
    //     // std::cout<<"info.platePic length:"<< info.platePic.size()<<std::endl;
    //     log_message(INFO,"info.platePic length:%d",info.platePic.size());
    // }

    // // 是否有车尾图像
    // if (object->get("tailImgBase64").isString()) {
    //     info.tailPic = object->get("tailImgBase64").toString();
    //     // std::cout<<"info.tailPic length:"<< info.tailPic.size()<<std::endl;
    //     log_message(INFO,"info.tailPic length:%d",info.tailPic.size());
    // }
    // // 是否有车身图像
    // if (object->get("sideImgBase64").isString()) {
    //     info.wholePic = object->get("sideImgBase64").toString();
    //     // std::cout<<"info.wholePic length:"<< info.wholePic.size()<<std::endl;
    //     log_message(INFO,"info.wholePic length:%d",info.wholePic.size());
    // }

    // // 车身颜色
    // if (object->get("vehicleColor").isString()) {
    //     string svehicleColor = object->get("vehicleColor").toString();
    //     //std::cout << "vehicleColor:" << svehicleColor << std::endl;
    //     if (qmVehColorNo.find(svehicleColor) != qmVehColorNo.end()) {
    //         info.vehColor = qmVehColorNo[svehicleColor];
    //     } else {
    //         info.vehColor = "未知";
    //     }
    //     // std::cout << "info.vehColor:" << info.vehColor << std::endl;
    //     log_message(INFO,"info.vehColor:%s",info.vehColor.c_str());
    // }

    //轴数
    if (object->get("axleCount").isNumeric()) {
        info.axleCount  = to_string(object->getValue<int>("axleCount"));
        dataRelayFlag |= 0x08;
        // std::cout << "info.axleCount:" << atoi(info.axleCount.c_str()) << std::endl;
        log_message(INFO,"info.axleCount:%d",atoi(info.axleCount.c_str()));
    }

    // double vehicleLengthMeter = 0;
    // // 是否有车辆尺寸 长
    // if (object->get("vehicleLengthMeter").isNumeric()) {
    //     vehicleLengthMeter = object->getValue<double>("vehicleLengthMeter");
    // }
    // double vehicleWidthMeter = 0;
    // // 是否有车辆尺寸 宽
    // if (object->get("vehicleWidthMeter").isNumeric()) {
    //     vehicleWidthMeter = object->getValue<double>("vehicleWidthMeter");
    // }
    // double vehicleHeightMeter = 0;
    // // 是否有车辆尺寸 高
    // if (object->get("vehicleHeightMeter").isNumeric()) {
    //     vehicleHeightMeter = object->getValue<double>("vehicleHeightMeter");
    // }

    // info.vehicleLengthMeter = to_string((short)(vehicleLengthMeter * 100));
    // info.vehicleWidthMeter = to_string((short)(vehicleWidthMeter * 100));
    // info.vehicleHeightMeter = to_string((short)(vehicleHeightMeter * 100));
    // info.vehSize = to_string((short)(vehicleLengthMeter * 100) * (short)(vehicleWidthMeter * 100) * (short)(vehicleHeightMeter * 100));
    // // std::cout << "info.vehSize(cm):" << info.vehSize << " 车长(cm):" << info.vehicleLengthMeter << " 车宽(cm):" << info.vehicleWidthMeter << " 车高(cm):" << info.vehicleHeightMeter << std::endl;
    // log_message(INFO,"info.vehSize(cm):%s 车长(cm):%s 车宽(cm):%s 车高(cm):%s",info.vehSize.c_str(),info.vehicleLengthMeter.c_str(),info.vehicleWidthMeter.c_str(),info.vehicleHeightMeter.c_str());
    
    // 厂商编号
    // info.deviceId = "0";

    log_message(INFO,"接收到车型数据 车牌:%s 车型:%s",info.vehPlate.c_str(),info.vehType.c_str());
    if(dataRelayFlag == 0x0F){
        //判断是否为主动模式/等待模式
        if(g_select_mode == 1){
            Send_VehicleFrame(ACTIVE,info);
        }else if(g_select_mode == 2){
            //上传数据到链表
            AIVehTypeMng::Instance().PushRegResult(info);   
        }
    }else{
        log_message(ERROR,"车型设备接收数据不全,dataRelayFlag=%02X",dataRelayFlag);
    }
    info.clearData();

}

std::string AIVT_RequestHandLer::currentDateToString()
{
    // static int i = 100000;
    // i++;
    // return to_string(i);
    time_t rawtime;
    struct tm *timeinfo;
    char buffer[80] = {0};

    time(&rawtime);
    timeinfo = localtime(&rawtime);

    strftime(buffer, sizeof(buffer), "%Y-%m-%d_%H-%M-%S", timeinfo);
    std::string str(buffer);
    return str;
}

void AIVT_RequestHandLer::handleHeartBeat(std::string &data)
{
    // AIVT_RequestHandLer::GetInstance().UpdateHeartTime();
}

void AIVT_RequestHandLer::handleVideoResult(std::string &data)
{
    Poco::JSON::Parser jsonParser;
    // std::cout << "handleVideoResult" << std::endl;
    log_message(INFO,"handleVideoResult");
    Poco::JSON::Object::Ptr object = jsonParser.parse(data).extract<Poco::JSON::Object::Ptr>();

    // 是否有五秒短视频
    if (object->get("videoBase64").isString()) {
        info.vehVideo = object->get("videoBase64").toString();
        // printf("info.vehVideo:%ld\n", info.vehVideo.size());
        log_message(INFO,"info.vehVideo length:%ld", info.vehVideo.size());
    }

}

void AIVT_RequestHandLer::saveFileFromBase64(const std::string &source, std::string fileName)
{
    std::istringstream in(source);
    std::ofstream out;
    out.open(fileName, std::ios_base::binary);
    Poco::Base64Decoder b64_d(in);

    std::copy(std::istreambuf_iterator<char>(b64_d),
              std::istreambuf_iterator<char>(),
              std::ostreambuf_iterator<char>(out));

    out.close();
}

void AIVT_RequestHandLer::genBinaryImg(void *srcImg, unsigned long srcImgSize, void *destImg, unsigned long *destImgSize)
{
    // 加载图片
    /*
    struct jpeg_decompress_struct decinfo;
    struct jpeg_error_mgr jerr;
    decinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&decinfo);
    jpeg_mem_src(&decinfo, (unsigned char *)srcImg,srcImgSize);
    jpeg_read_header(&decinfo, TRUE);
    jpeg_start_decompress(&decinfo);
    int width = decinfo.output_width;
    int height = decinfo.output_height;
    unsigned char *data = (unsigned char *) malloc(decinfo.output_height * decinfo.output_width * decinfo.output_components);
    unsigned char *line_pointer;
    int i = 0;
    while (decinfo.output_scanline < decinfo.image_height) {
        line_pointer = data + i * decinfo.output_width * decinfo.output_components;
        jpeg_read_scanlines(&decinfo, &line_pointer, 1);
        i ++;
    }
    jpeg_finish_decompress(&decinfo);
    jpeg_destroy_decompress(&decinfo);

    //转换二值图
    unsigned long long nGrayTotal=0;
    unsigned long nPixelCount=0;
    unsigned char *pos;
    for(int x=0;x<width;x++)
    {
        for(int y=0;y<height;y++)
        {
            pos = data + (y * width + x) * 3;
            nGrayTotal+=pos[0]+pos[1]+pos[2];
            nPixelCount++;
        }
    }

    int nGrayscal=nGrayTotal/nPixelCount/3;
    std::cout<<"nGrayscal:"<<nGrayscal<<std::endl;
    if(nGrayscal<20)
        nGrayscal=20;
    else if(nGrayscal>235)
        nGrayscal=235;

    int nGray=0;
    for(int x=0;x<width;x++)
    {
        for(int y=0;y<height;y++)
        {
            pos = data + (y * width + x) * 3;
            nGray=(pos[0]+pos[1]+pos[2])/3;
            if(nGray>nGrayscal)
                nGray=255;
            else
                nGray=0;
            pos[0] = nGray;
            pos[1] = nGray;
            pos[2] = nGray;

        }
    }

    //输出图片
    struct jpeg_compress_struct cinfo;
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);

    memset(destImg,0,*destImgSize);
    jpeg_mem_dest(&cinfo, (unsigned char **)&destImg,destImgSize);

    cinfo.image_width = width;
    cinfo.image_height = height;
    cinfo.in_color_space = JCS_RGB;
    cinfo.input_components = 3;
    jpeg_set_defaults(&cinfo);
    jpeg_start_compress(&cinfo, TRUE);
    i = 0;
    while (cinfo.next_scanline < cinfo.image_height) {
        line_pointer = data + i * cinfo.image_width * cinfo.input_components;
        jpeg_write_scanlines(&cinfo, &line_pointer, 1);
        i ++;
    }
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    free(data);
    */
}

HTTPRequestHandler *RequestHandlerFactory::createRequestHandler(const HTTPServerRequest &request)
{
    return new AIVT_RequestHandLer();
}
