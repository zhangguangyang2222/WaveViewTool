#include "smoothline.h"
#include "paramwidget.h"
#include <QDebug>

#ifdef QT_DEBUG
extern unsigned int m_ecgIndex;
#endif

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

int ac::checkIndexForRwave(QVector<short>& input_ecg, int front_ref_len, int voltage_threshold)
{
    short prev_avg = 0;

    for (int i = front_ref_len; i < input_ecg.size(); i++)
    {
        prev_avg = 1.0f * summary(input_ecg, i - front_ref_len, i-1) / front_ref_len;

#ifdef QT_DEBUG
        qDebug() << "##############################################################";
        qDebug() << "voltage_threshold:" << voltage_threshold;
        qDebug() << "prev_avg:" << prev_avg;
        qDebug() << "input_ecg[i]:" << input_ecg[i];
        //qDebug() << "post_avg:" << post_avg;
        qDebug() << "##############################################################";
        ParamWidget::writeECGDataToFile("ecglog.txt", QString("prev_avg:%1, voltage_threshold:%2, input_ecg[i]:%3, timestamp:%4\n").arg(prev_avg).arg(voltage_threshold).arg(input_ecg[i]).arg(m_ecgIndex));
#endif

        if (prev_avg <= voltage_threshold && input_ecg[i] >= voltage_threshold)
        {
#ifdef QT_DEBUG
            qDebug() << "find it....................,timestamp:" << m_ecgIndex;
            ParamWidget::writeECGDataToFile("ecglog.txt", QString("find it....................,timestamp:%1\n").arg(m_ecgIndex));
            if (i != -1)
            {
                ParamWidget::writeECGDataToFile("ecglog.txt", QString("rIndex:%1\n").arg(i));
            }
#endif
            return i;
        }
    }

    return -1;
}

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

