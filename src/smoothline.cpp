#include "smoothline.h"
#include <QDebug>

short summary(QVector<short>& data, int startIndex, int endIndex)
{
    short sum = 0;
    if (data.size() - 1 < endIndex || startIndex > endIndex)
    {
        return 0xFFFF;
    }
    for (int i = startIndex; i < endIndex + 1; i++)
    {
        sum += data[i];
    }
    
    return sum;
}

void ac::SmoothECGSignal(QVector<short>& input_ecg, QVector<short>& output_ecg, int window_size)
{
    // 如果数据长度小于窗口大小，则调整窗口大小
    if (input_ecg.size() < window_size)
    {
        window_size = input_ecg.size();
        if (window_size == 0)
        {
            return;
        }
    }
    // 确保 output_ecg 的大小与 input_ecg 相同
    output_ecg.resize(input_ecg.size());

    QVector<double> temp(input_ecg.size(), 0.0);  // 使用临时 double 数组来计算

    // 用于计算平均的累计和
    double sum = 0;
    int count = 0;

    // 初始化前 half_window 的和
    for (int i = 0; i < window_size / 2 && i < input_ecg.size(); i++)
    {
        sum += input_ecg[i];
        count++;
    }

    // 计算平滑值
    for (int i = 0; i < input_ecg.size(); i++)
    {
        // 添加窗口右侧新元素（如果存在）
        if (i + window_size / 2 < input_ecg.size())
        {
            sum += input_ecg[i + window_size / 2];
            count++;
        }

        // 计算平均并存储结果
        temp[i] = sum / count;

        // 移除窗口左侧旧元素（如果存在）
        if (i - window_size / 2 >= 0)
        {
            sum -= input_ecg[i - window_size / 2];
            count--;
        }
    }

    // 将平滑结果存入 output_ecg 中
    for (int i = 0; i < input_ecg.size(); i++)
    {
        output_ecg[i] = static_cast<short>(temp[i]);
    }
}
#include <QDateTime>
#include <QFile>
void writeECGDataToFile(const QString& fileName, const QString str)
{
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::WriteOnly)) {
        qWarning() << "Could not open file" << fileName << "for writing";
        return;
    }

    QTextStream out(&file);

    out << str << "\n";

    file.close();
}
int ac::checkIndexForRwave(QVector<short>& input_ecg, int front_ref_len, int voltage_threshold)
{
    short prev_avg = 0;
    for (int i = front_ref_len; i < input_ecg.size(); i++)
    {
        prev_avg = 1.0f * summary(input_ecg, i - front_ref_len, i-1) / front_ref_len;
        //double post_avg = 1.0f * summary(input_ecg, input_ecg.size() - refLen, input_ecg.size() - 1) / refLen;
#if 1
        qDebug() << "##############################################################";
        qDebug() << "voltage_threshold:" << voltage_threshold;
        qDebug() << "prev_avg:" << prev_avg;
        qDebug() << "input_ecg[i]:" << input_ecg[i];
        //qDebug() << "post_avg:" << post_avg;
        qDebug() << "##############################################################";
        writeECGDataToFile("ecglog.txt", QString("prev_avg:%1, voltage_threshold:%2, input_ecg[i]:%3, timestamp:%4\n").arg(prev_avg).arg(voltage_threshold).arg(input_ecg[i]).arg(QDateTime::currentMSecsSinceEpoch()));
#endif
        if (prev_avg <= voltage_threshold && input_ecg[i] >= voltage_threshold)
        {
            qDebug() << "find it....................,timestamp:" << QDateTime::currentMSecsSinceEpoch();
            writeECGDataToFile("ecglog.txt", QString("find it....................,timestamp:%1\n").arg(QDateTime::currentMSecsSinceEpoch()));
            if (i != -1)
            {
                writeECGDataToFile("ecglog.txt", QString("rIndex:%1\n").arg(i));
            }
            return i;
        }
    }

    return -1;
}



#if 0
int ac::SmoothECGSignal(QVector<short>& input_ecg, QVector<short>& output_ecg, int window_size, int voltage_threshold) 
{
    // 如果数据长度小于窗口大小，则调整窗口大小
    if (input_ecg.size() < window_size) 
    {
        window_size = input_ecg.size();
        if (window_size == 0) 
        {
            return 0;  // 没有数据，返回0表示没有R波
        }
    }

    // 确保 output_ecg 的大小与 input_ecg 相同
    output_ecg.resize(input_ecg.size());

    QVector<double> temp(input_ecg.size(), 0.0);  // 使用临时 double 数组来计算

    // 用于计算平均的累计和
    double sum = 0;
    int count = 0;

    // 初始化前 half_window 的和
    for (int i = 0; i < window_size / 2 && i < input_ecg.size(); i++) 
    {
        sum += input_ecg[i];
        count++;
    }

    // 计算平滑值
    for (int i = 0; i < input_ecg.size(); i++) 
    {
        // 添加窗口右侧新元素（如果存在）
        if (i + window_size / 2 < input_ecg.size()) 
        {
            sum += input_ecg[i + window_size / 2];
            count++;
        }

        // 计算平均并存储结果
        temp[i] = sum / count;

        // 移除窗口左侧旧元素（如果存在）
        if (i - window_size / 2 >= 0) 
        {
            sum -= input_ecg[i - window_size / 2];
            count--;
        }
    }

    // 将平滑结果存入 output_ecg 中
    for (int i = 0; i < input_ecg.size(); i++) 
    {
        output_ecg[i] = static_cast<short>(temp[i]);
    }

    // 检测R波：只记录上升趋势中的最大值
    bool is_rising = false;   // 追踪上升趋势
    int max_value = voltage_threshold;  // 记录上升趋势中的最大值
    int r_wave_index = 0;     // 用于存储R波的索引值

    for (int i = 1; i < input_ecg.size() - 1; i++) 
    {
        // 判断是否有上升趋势并超过阈值
        if (input_ecg[i] > voltage_threshold && input_ecg[i] > input_ecg[i - 1]) 
        {
            is_rising = true;
            // 如果当前值比已记录的最大值大，更新最大值及其索引
            if (input_ecg[i] > max_value) 
            {
                max_value = input_ecg[i];
                r_wave_index = i;
            }
        }
        // 如果出现下降趋势，结束上升趋势
        else if (input_ecg[i] < input_ecg[i - 1]) 
        {
            if (is_rising) 
            {
                break;  // 一旦下降趋势开始，结束检测
            }
        }
    }

    return r_wave_index;  // 返回R波的索引值，未检测到则为0
}
#endif


#if 0
int ac::SmoothECGSignal(QVector<short>& input_ecg, int window_size, int voltage_threshold) {
    // 如果数据长度小于窗口大小，则调整窗口大小
    if (input_ecg.size() < window_size) {
        window_size = input_ecg.size();
        if (window_size == 0) {
            return 0;  // 没有数据，返回0表示没有R波
        }
    }

    QVector<short> output_ecg(input_ecg.size(), 0);
    QVector<double> temp(input_ecg.size(), 0.0);  // 使用临时 double 数组来计算

    // 用于计算平均的累计和
    double sum = 0;
    int count = 0;

    // 初始化前 half_window 的和
    for (int i = 0; i < window_size / 2 && i < input_ecg.size(); i++) {
        sum += input_ecg[i];
        count++;
    }

    // 计算平滑值
    for (int i = 0; i < input_ecg.size(); i++) {
        // 添加窗口右侧新元素（如果存在）
        if (i + window_size / 2 < input_ecg.size()) {
            sum += input_ecg[i + window_size / 2];
            count++;
        }

        // 计算平均并存储结果
        temp[i] = sum / count;

        // 移除窗口左侧旧元素（如果存在）
        if (i - window_size / 2 >= 0) {
            sum -= input_ecg[i - window_size / 2];
            count--;
        }
    }

    // 将 double 结果转换回 short
    for (int i = 0; i < input_ecg.size(); i++) {
        output_ecg[i] = static_cast<short>(temp[i]);
    }

    // 将平滑后的数据写回原向量
    input_ecg = output_ecg;

    // 检测R波：只记录上升趋势中的最大值
    bool is_rising = false;   // 追踪上升趋势
    int max_value = voltage_threshold;  // 记录上升趋势中的最大值
    int r_wave_index = 0;     // 用于存储R波的索引值

    for (int i = 1; i < input_ecg.size() - 1; i++) {
        // 判断是否有上升趋势并超过阈值
        if (input_ecg[i] > voltage_threshold && input_ecg[i] > input_ecg[i - 1]) {
            is_rising = true;
            // 如果当前值比已记录的最大值大，更新最大值及其索引
            if (input_ecg[i] > max_value) {
                max_value = input_ecg[i];
                r_wave_index = i;
            }
        }
        // 如果出现下降趋势，结束上升趋势
        else if (input_ecg[i] < input_ecg[i - 1]) {
            if (is_rising) {
                break;  // 一旦下降趋势开始，结束检测
            }
        }
    }

    return r_wave_index;  // 返回R波的索引值，未检测到则为0
}
#endif

#if 0
int ac::SmoothECGSignal(QVector<short>& input_ecg, int window_size, int voltage_threshold) {
    // 如果数据长度小于窗口大小，则调整窗口大小
    if (input_ecg.size() < window_size) {
        window_size = input_ecg.size();
        if (window_size == 0) {
            qDebug() << "input_ecg.size() < window_size" << "input_ecg.size():" << input_ecg.size() << "window_size:" << window_size;
            return 0;  // 没有数据，返回0表示没有R波
        }
    }

    QVector<short> output_ecg(input_ecg.size(), 0);
    QVector<double> temp(input_ecg.size(), 0.0);  // 使用临时 double 数组来计算

    // 用于计算平均的累计和
    double sum = 0;
    int count = 0;

    // 初始化前 half_window 的和
    for (int i = 0; i < window_size / 2 && i < input_ecg.size(); i++) {
        sum += input_ecg[i];
        count++;
    }

    // 计算平滑值
    for (int i = 0; i < input_ecg.size(); i++) {
        // 添加窗口右侧新元素（如果存在）
        if (i + window_size / 2 < input_ecg.size()) {
            sum += input_ecg[i + window_size / 2];
            count++;
        }

        // 计算平均并存储结果
        temp[i] = sum / count;

        // 移除窗口左侧旧元素（如果存在）
        if (i - window_size / 2 >= 0) {
            sum -= input_ecg[i - window_size / 2];
            count--;
        }
    }

    // 将 double 结果转换回 short
    for (int i = 0; i < input_ecg.size(); i++) {
        output_ecg[i] = static_cast<short>(temp[i]);
    }

    // 将平滑后的数据写回原向量
    input_ecg = output_ecg;

    // 检测R波：需要同时满足阈值、电压上升和下降趋势
    bool is_rising = false;   // 追踪上升趋势
    bool is_falling = false;  // 追踪下降趋势
    int r_wave_index = 0;     // 用于存储R波的索引值

    for (int i = 1; i < input_ecg.size() - 1; i++) {
        // 判断是否有上升趋势
        if (input_ecg[i] > voltage_threshold && input_ecg[i] > input_ecg[i - 1]) {
            qDebug() << "is_rising";
            is_rising = true;
        }

        // 当有上升趋势并超过阈值后，检查是否有下降趋势
        //if (is_rising && input_ecg[i] > voltage_threshold && input_ecg[i] > input_ecg[i + 1]) {
        //    qDebug() << "is_falling";
        //    is_falling = true;
        //}

        // 确认R波：上升趋势后紧接着下降趋势，且超过阈值
        if (is_rising && is_falling) {
            qDebug() << "find R .......";
            r_wave_index = i;  // 记录R波的索引位置
            break;  // 一旦检测到R波，直接退出循环
        }

        // 重置状态
        if (input_ecg[i] < voltage_threshold) {
            is_rising = false;
            is_falling = false;
        }
    }

    return r_wave_index;  // 返回R波的索引值，未检测到则为0
}
#endif


#if 0
void ac::SmoothECGSignal(QVector<short> &input_ecg, int window_size)
{
    // 如果数据长度小于窗口大小，则调整窗口大小
    if (input_ecg.size() < window_size) 
    {
        window_size = input_ecg.size();
        if (window_size == 0) 
        {  // 检查是否没有数据
            return;
        }
    }

    QVector<short> output_ecg(input_ecg.size(), 0);
    QVector<double> temp(input_ecg.size(), 0.0); // 使用临时 double 数组来计算

    // 用于计算平均的累计和
    double sum = 0;
    int count = 0;

    // 初始化前 half_window 的和
    for (int i = 0; i < window_size / 2 && i < input_ecg.size(); i++) 
    {
        sum += input_ecg[i];
        count++;
    }

    // 计算平滑值
    for (int i = 0; i < input_ecg.size(); i++) 
    {
        // 添加窗口右侧新元素（如果存在）
        if (i + window_size / 2 < input_ecg.size()) 
        {
            sum += input_ecg[i + window_size / 2];
            count++;
        }

        // 计算平均并存储结果
        temp[i] = sum / count;

        // 移除窗口左侧旧元素（如果存在）
        if (i - window_size / 2 >= 0) 
        {
            sum -= input_ecg[i - window_size / 2];
            count--;
        }
    }

    // 将 double 结果转换回 short
    for (int i = 0; i < input_ecg.size(); i++) 
    {
        output_ecg[i] = static_cast<short>(temp[i]);
    }

    // 将平滑后的数据写回原向量
    input_ecg = output_ecg;
}
#endif

