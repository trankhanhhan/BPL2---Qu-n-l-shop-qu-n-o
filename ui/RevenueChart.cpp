#include "RevenueChart.h"
#include "Widgets.h"
#include <QPainter>
#include <algorithm>

RevenueChart::RevenueChart(QDate end,const std::array<long double,7>& values)
    : end(end), values(values) {
    setMinimumHeight(200);
    setAccessibleName("Biểu đồ doanh thu bảy ngày");
    QStringList details;
    for(int i=0;i<7;++i) details << end.addDays(i-6).toString("dd/MM")+" · "+money(values[i]);
    setToolTip(details.join("\n"));
}
void RevenueChart::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    auto peak=*std::max_element(values.begin(),values.end());
    int margin=qMax(58,fontMetrics().horizontalAdvance(money(peak))+10);
    QRectF plot(margin,12,qMax(20,width()-margin-14),height()-44);
    for(int tick=0;tick<=3;++tick){
        double y=plot.bottom()-tick*plot.height()/3;
        painter.setPen(QColor("#E4E9F0"));
        painter.drawLine(QPointF(plot.left(),y),QPointF(plot.right(),y));
        if(peak>0 || tick==0){
            painter.setPen(QColor("#64748B"));
            painter.drawText(QRectF(0,y-10,margin-9,20),Qt::AlignRight|Qt::AlignVCenter,money(peak*tick/3));
        }
    }
    double slot=plot.width()/7;
    for(int i=0;i<7;++i){
        double x=plot.left()+i*slot;
        if(peak>0 && values[i]>0){
            double h=plot.height()*double(values[i]/peak);
            painter.setPen(Qt::NoPen);painter.setBrush(QColor("#0078D4"));
            painter.drawRoundedRect(QRectF(x+slot*.21,plot.bottom()-h,slot*.58,h),3,3);
        }
        painter.setPen(QColor("#64748B"));
        painter.drawText(QRectF(x,plot.bottom()+5,slot,24),Qt::AlignCenter,end.addDays(i-6).toString("dd/MM"));
    }
    if(peak==0)painter.drawText(plot,Qt::AlignCenter,"Chưa có doanh thu trong 7 ngày này");
}
