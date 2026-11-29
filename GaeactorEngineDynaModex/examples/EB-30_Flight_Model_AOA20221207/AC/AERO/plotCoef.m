function plotCoef(Vx,VData,VColorplot,LegendStr,FigCnt,Strxlabel,Vylabel,Ninterval)
figure(FigCnt)
[M,N]   = size(VData);
hold on;
for(i=1:Ninterval:M)
    Colorplot       = VColorplot(i,:);
    plot(Vx,VData(i,:),'LineWidth',2,'Color',Colorplot);
end
box on;
grid on;
xlabel(Strxlabel);
ylabel(Vylabel{FigCnt});
legend(LegendStr);
