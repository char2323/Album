#include "protreewidget.h"
#include <QDir>
#include "protreeitem.h"
#include "const.h"
#include <QHeaderView>
#include <QGuiApplication>
#include <QMenu>
#include <QFile>
#include <QFileDialog>
#include "protreethread.h"
#include "removeprodialog.h"

ProTreeWidget::ProTreeWidget(QWidget *parent):QTreeWidget(parent),_active_item(nullptr),
    _right_btn_item(nullptr),_dialog_progress(nullptr),_selected_item(nullptr),
    _thread_creat_pro(nullptr),_thread_open_pro(nullptr),_open_progressdlg(nullptr) {
    this->header()->hide();
    connect(this,&ProTreeWidget::itemPressed,this,&ProTreeWidget::SlotItemPressed);
    _action_import = new QAction(QIcon(":/pic/add.png"),tr("导入文件"),this);
    _action_closepro = new QAction(QIcon(":/pic/close.png"),tr("关闭文件"),this);
    _action_setstart = new QAction(QIcon(":/pic/set.png"),tr("设置活动项目"),this);
    _action_slideshow = new QAction(QIcon(":/pic/slide.png"),tr("轮播图播放"),this);
    connect(_action_import,&QAction::triggered,this,&ProTreeWidget::SlotImport);
    connect(_action_setstart,&QAction::triggered,this,&ProTreeWidget::SlotSetActive);
    connect(_action_closepro,&QAction::triggered,this,&ProTreeWidget::SlotClosePro);

    connect(this,&ProTreeWidget::itemDoubleClicked,this,&ProTreeWidget::SlotDoubleClick);

}

void ProTreeWidget::AddProToTree(const QString name, const QString path)
{
    QDir dir(path);
    QString file_path = dir.absoluteFilePath(name);
    if(_set_path.find(file_path)!=_set_path.end()){
        return ;
    }
    QDir pro_dir(file_path);
    if(!pro_dir.exists()){
        bool enable = pro_dir.mkpath(file_path);
        if(!enable){
            return ;
        }
    }

    _set_path.insert(file_path);
    auto item = new ProTreeItem(this,name,file_path,TreeItemPro);
    item->setData(0,Qt::DisplayRole,name);
    item->setIcon(0,QIcon(":/pic/open.png"));
    item->setData(0,Qt::ToolTipRole,file_path);

    this->addTopLevelItem(item);



}

void ProTreeWidget::SlotItemPressed(QTreeWidgetItem *pressedItem, int column)
{
    qDebug()<<"SlotItemPressed";
    if(QGuiApplication::mouseButtons()==Qt::RightButton){
        QMenu menu(this);
        int itemtype = pressedItem->type();
        if(itemtype==TreeItemPro){
            _right_btn_item = pressedItem;
            menu.addAction(_action_import);
            menu.addAction(_action_slideshow);
            menu.addAction(_action_closepro);
            menu.addAction(_action_setstart);
            menu.exec(QCursor::pos());
        }
    }

}

void ProTreeWidget::SlotImport()
{
    QFileDialog file_dialog;
    file_dialog.setFileMode(QFileDialog::Directory);
    file_dialog.setWindowTitle(tr("请选择要导入的文件夹"));
    QString path = "";
    if(!_right_btn_item){
        qDebug()<<"_right_btn_item is empty."<<Qt::endl;
        return ;
    }

    path = dynamic_cast<ProTreeItem*>(_right_btn_item)->GetPath();
    file_dialog.setDirectory(path);
    file_dialog.setViewMode(QFileDialog::Detail);

    QStringList fileNames;
    if(file_dialog.exec()){
        fileNames = file_dialog.selectedFiles();
    }
    if(fileNames.length()<=0){
        return;
    }

    QString import_path = fileNames.at(0);
    int file_count = 0;
    _dialog_progress = new QProgressDialog(this);

    _thread_creat_pro = std::make_shared<ProTreeThread>(import_path, path, _right_btn_item, 0, this, _right_btn_item, nullptr);
    connect(_thread_creat_pro.get(),&ProTreeThread::SigUpdateProgress,this,&ProTreeWidget::SlotUpdateProgress);
    // 这里使用get是因为_thread_creat_pro是一个智能指针类型，需要用get来得到裸指针
    connect(_thread_creat_pro.get(),&ProTreeThread::SigFinishProgress,this,&ProTreeWidget::SlotFinishProgress);

    connect(_dialog_progress,&QProgressDialog::canceled,this,&ProTreeWidget::SlotCancelProgress);
    connect(this,&ProTreeWidget::SigCancelProgress,_thread_creat_pro.get(),&ProTreeThread::SlotCancelProgress);

    _thread_creat_pro->start();

    _dialog_progress->setWindowTitle("Please wait...");
    _dialog_progress->setFixedHeight(PROGRESS_WIDTH);
    _dialog_progress->setRange(0,PROGRESS_WIDTH);
    _dialog_progress->exec();


}

void ProTreeWidget::SlotUpdateProgress(int count)
{
    if(!_dialog_progress){
        return ;
    }
    if(count>=PROGRESS_MAX){
        _dialog_progress->setValue(count%PROGRESS_MAX);
    }else{
        _dialog_progress->setValue(count);
    }

}

void ProTreeWidget::SlotFinishProgress()
{
    _dialog_progress->setValue(PROGRESS_MAX);
    _dialog_progress->deleteLater();

}

void ProTreeWidget::SlotCancelProgress()
{
    emit SigCancelProgress();
    delete _dialog_progress;
    _dialog_progress = nullptr;

}

void ProTreeWidget::SlotSetActive()
{
    if(!_right_btn_item){
        return ;
    }
    QFont nullFont;
    nullFont.setBold(false);

    if(_active_item){
        _active_item->setFont(0,nullFont);
    }
    _active_item = _right_btn_item;
    nullFont.setBold(true);
    _active_item->setFont(0,nullFont);
}

void ProTreeWidget::SlotClosePro()
{
    RemoveProDialog remove_pro_dialog;
    auto res = remove_pro_dialog.exec();
    if(res!=QDialog::Accepted){
        return ;
    }

    bool b_remove = remove_pro_dialog.IsRemoved();
    auto index_right_btn = this->indexOfTopLevelItem(_right_btn_item);
    auto protreeitem = dynamic_cast<ProTreeItem*>(_right_btn_item);
    auto selecteditem = dynamic_cast<ProTreeItem*>(_selected_item);
    auto delete_path = protreeitem->GetPath();
    _set_path.remove(delete_path);
    if(b_remove){
        QDir delete_dir(delete_path);
        delete_dir.removeRecursively();
    }
    if(protreeitem == _active_item){
        _active_item = nullptr;
    }

    if(selecteditem&&protreeitem==selecteditem->GetRoot()){
        selecteditem = nullptr;
        _selected_item = nullptr;
        emit SigClearSelectef();
    }

    delete this->takeTopLevelItem(index_right_btn);
    _right_btn_item = nullptr;


}

void ProTreeWidget::SlotUpdateOpenProgress(int count)
{
    if(!_open_progressdlg){
        return ;
    }
    if(count>=PROGRESS_MAX){
        _open_progressdlg->setValue(count%PROGRESS_MAX);
    }else{
        _open_progressdlg->setValue(count);
    }

}

void ProTreeWidget::SlotFinishOpenProgress()
{
    _open_progressdlg->setValue(PROGRESS_MAX);
    _open_progressdlg->deleteLater();

}

void ProTreeWidget::SlotCancelOpenProgress()
{
    emit SigCancelOpenProgress();
    delete _open_progressdlg;
    _open_progressdlg = nullptr;

}

void ProTreeWidget::SlotDoubleClick(QTreeWidgetItem *doubleItem, int col)
{
    if(QGuiApplication::mouseButtons() == Qt::LeftButton){
        auto tree_doubleItem = dynamic_cast<ProTreeItem*>(doubleItem);
        if(!tree_doubleItem){
            return ;
        }
        int itemtype = tree_doubleItem->type();
        if(itemtype == TreeItemPic){
            emit SigUpdateSelected(tree_doubleItem->GetPath());
            _selected_item = doubleItem;
        }
    }

}

void ProTreeWidget::SlotOpenPro(const QString &path)
{
    if(_set_path.find(path)!=_set_path.end()){
        return ;
    }
    _set_path.insert(path);
    int file_count = 0;
    QDir pro_dir(path);
    QString proname = pro_dir.dirName();

    _thread_open_pro = std::make_shared<OpenTreeThread>(path,file_count,this,nullptr);

    _open_progressdlg = new QProgressDialog(this);
    connect(_thread_open_pro.get(),&OpenTreeThread::SigUpdateProgress,this,&ProTreeWidget::SlotUpdateOpenProgress);
    // 这里使用get是因为_thread_creat_pro是一个智能指针类型，需要用get来得到裸指针
    connect(_thread_open_pro.get(),&OpenTreeThread::SigFinishProgress,this,&ProTreeWidget::SlotFinishOpenProgress);
    connect(_open_progressdlg,&QProgressDialog::canceled,this,&ProTreeWidget::SlotCancelOpenProgress);
    connect(this,&ProTreeWidget::SigCancelOpenProgress,_thread_open_pro.get(),&OpenTreeThread::SlotCancelOpenProgress);

    _thread_open_pro->start();
    _open_progressdlg->setWindowTitle("Please wait...");
    _open_progressdlg->setFixedHeight(PROGRESS_WIDTH);
    _open_progressdlg->setRange(0,PROGRESS_WIDTH);
    _open_progressdlg->exec();


}

void ProTreeWidget::SlotNextShow()
{
    if(!_selected_item){
        return ;
    }
    auto curItem = dynamic_cast<ProTreeItem*>(_selected_item)->GetNextItem();
    if(!curItem){
        return;
    }
    emit SigUpdatePic(curItem->GetPath());
    _selected_item = curItem;
    this->setCurrentItem(curItem);


}

void ProTreeWidget::SlotPreShow()
{
     if(!_selected_item){
        return ;
    }
    auto curItem = dynamic_cast<ProTreeItem*>(_selected_item)->GetPreItem();
    if(!curItem){
        return;
    }
    emit SigUpdatePic(curItem->GetPath());
    _selected_item = curItem;
    this->setCurrentItem(curItem);
}

