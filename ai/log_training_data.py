"""
串口数据记录器: 连接 STM32, 将所有 FB 数据保存为 CSV 训练数据集

用法:
  1. 关闭 Qt 上位机 (同一串口不能两个程序同时打开)
  2. python log_training_data.py COM3
  3. 在设备上手动改变目标电流/负载, 制造各种工况
  4. Ctrl+C 停止, CSV 自动保存

输出 CSV 列:
  timestamp, target_mA, measured_mA, error_mA, current_amp, flag

后续用 process_log.py 将 CSV 转换为训练样本 (input→label 对)
"""

import sys
import csv
import time
import serial
from datetime import datetime


def main():
    if len(sys.argv) < 2:
        print("用法: python log_training_data.py <COM口>  [波特率]")
        print("示例: python log_training_data.py COM3")
        print("      python log_training_data.py COM3 921600")
        sys.exit(1)

    port = sys.argv[1]
    baud = int(sys.argv[2]) if len(sys.argv) > 2 else 921600

    # 生成文件名 (带时间戳)
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    csv_filename = f"fb_log_{timestamp}.csv"

    print(f"连接 {port} @ {baud} bps ...")
    ser = serial.Serial(port, baud, timeout=1)
    print(f"已连接! 记录中... 数据保存到 {csv_filename}")
    print("按 Ctrl+C 停止\n")

    # CSV 表头
    fieldnames = ['timestamp', 'target_mA', 'measured_mA', 'error_mA', 'current_amp', 'flag']
    csvfile = open(csv_filename, 'w', newline='')
    writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
    writer.writeheader()

    sample_count = 0
    buffer = ""

    try:
        while True:
            # 读串口数据
            data = ser.read(ser.in_waiting or 1).decode('utf-8', errors='ignore')
            buffer += data

            # 按行解析
            while '\n' in buffer:
                line, buffer = buffer.split('\n', 1)
                line = line.strip()

                if not line.startswith("FB,"):
                    continue

                # 解析: FB,<measured>,<target>,<flag>,<amp>
                parts = line[3:].split(',')
                if len(parts) < 4:
                    continue

                try:
                    measured = float(parts[0])
                    target = float(parts[1])
                    flag = int(parts[2])
                    amp = int(parts[3]) if len(parts) >= 4 else 0
                except (ValueError, IndexError):
                    continue

                error_mA = target - measured
                ts = datetime.now().strftime("%H:%M:%S.%f")[:-3]

                # 写入 CSV
                writer.writerow({
                    'timestamp': ts,
                    'target_mA': target,
                    'measured_mA': measured,
                    'error_mA': error_mA,
                    'current_amp': amp,
                    'flag': flag,
                })

                sample_count += 1
                if sample_count % 20 == 0:
                    print(f"\r已记录 {sample_count} 条  |  最近: 目标={target:.2f}mA, "
                          f"实测={measured:.2f}mA, 误差={error_mA:+.2f}mA, 幅度={amp}", end='')

    except KeyboardInterrupt:
        pass
    finally:
        csvfile.close()
        ser.close()
        print(f"\n\n✅ 停止。共记录 {sample_count} 条数据")
        print(f"   保存到: {csv_filename}")
        print(f"   下一步: python process_log.py {csv_filename}")


if __name__ == '__main__':
    main()
