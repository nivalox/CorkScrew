.class public Lcom/rokori/client/Cork;
.super Ljava/lang/Object;
.implements Landroid/view/View$OnClickListener;
.implements Landroid/view/View$OnTouchListener;
.implements Ljava/lang/Runnable;
.implements Landroid/text/TextWatcher;

# ---- merged helper: replaces Click, Drag, Run, Tick and Watch ----
#
# new Cork(int id)   click listener / Runnable / TextWatcher: every callback calls ActivityNativeMain.act(id)
#                    (Click(id) = Cork(id), Tick = Cork(11), Watch = Cork(7), Run = Cork(15))
# new Cork(wm, lp, view)   touch listener that drags the window and calls toggle() on a tap (was Drag)

# id sent to ActivityNativeMain.act()
.field private id:I

# drag state (only used by the 3-argument constructor)
.field private wm:Landroid/view/WindowManager;
.field private lp:Landroid/view/WindowManager$LayoutParams;
.field private target:Landroid/view/View;
.field private sx:I
.field private sy:I
.field private tx:F
.field private ty:F
.field private moved:Z

.method public constructor <init>(I)V
    .registers 2
    invoke-direct {p0}, Ljava/lang/Object;-><init>()V
    iput p1, p0, Lcom/rokori/client/Cork;->id:I
    return-void
.end method

.method public constructor <init>(Landroid/view/WindowManager;Landroid/view/WindowManager$LayoutParams;Landroid/view/View;)V
    .registers 4
    invoke-direct {p0}, Ljava/lang/Object;-><init>()V
    iput-object p1, p0, Lcom/rokori/client/Cork;->wm:Landroid/view/WindowManager;
    iput-object p2, p0, Lcom/rokori/client/Cork;->lp:Landroid/view/WindowManager$LayoutParams;
    iput-object p3, p0, Lcom/rokori/client/Cork;->target:Landroid/view/View;
    return-void
.end method

# ---- View$OnClickListener ----
.method public onClick(Landroid/view/View;)V
    .registers 3
    iget v0, p0, Lcom/rokori/client/Cork;->id:I
    invoke-static {v0}, Lcom/roblox/client/ActivityNativeMain;->act(I)V
    return-void
.end method

# ---- Runnable ----
.method public run()V
    .registers 2
    iget v0, p0, Lcom/rokori/client/Cork;->id:I
    invoke-static {v0}, Lcom/roblox/client/ActivityNativeMain;->act(I)V
    return-void
.end method

# ---- TextWatcher ----
.method public afterTextChanged(Landroid/text/Editable;)V
    .registers 3
    iget v0, p0, Lcom/rokori/client/Cork;->id:I
    invoke-static {v0}, Lcom/roblox/client/ActivityNativeMain;->act(I)V
    return-void
.end method

.method public beforeTextChanged(Ljava/lang/CharSequence;III)V
    .registers 5
    return-void
.end method

.method public onTextChanged(Ljava/lang/CharSequence;III)V
    .registers 5
    return-void
.end method

# ---- View$OnTouchListener (drag) ----
.method public onTouch(Landroid/view/View;Landroid/view/MotionEvent;)Z
    .registers 10

    invoke-virtual {p2}, Landroid/view/MotionEvent;->getAction()I
    move-result v0
    iget-object v1, p0, Lcom/rokori/client/Cork;->lp:Landroid/view/WindowManager$LayoutParams;

    if-nez v0, :not_down
    iget v2, v1, Landroid/view/WindowManager$LayoutParams;->x:I
    iput v2, p0, Lcom/rokori/client/Cork;->sx:I
    iget v2, v1, Landroid/view/WindowManager$LayoutParams;->y:I
    iput v2, p0, Lcom/rokori/client/Cork;->sy:I
    invoke-virtual {p2}, Landroid/view/MotionEvent;->getRawX()F
    move-result v2
    iput v2, p0, Lcom/rokori/client/Cork;->tx:F
    invoke-virtual {p2}, Landroid/view/MotionEvent;->getRawY()F
    move-result v2
    iput v2, p0, Lcom/rokori/client/Cork;->ty:F
    const/4 v2, 0x0
    iput-boolean v2, p0, Lcom/rokori/client/Cork;->moved:Z
    goto :done

    :not_down
    const/4 v2, 0x2
    if-ne v0, v2, :not_move

    invoke-virtual {p2}, Landroid/view/MotionEvent;->getRawX()F
    move-result v2
    iget v3, p0, Lcom/rokori/client/Cork;->tx:F
    sub-float/2addr v2, v3
    float-to-int v2, v2
    invoke-virtual {p2}, Landroid/view/MotionEvent;->getRawY()F
    move-result v3
    iget v4, p0, Lcom/rokori/client/Cork;->ty:F
    sub-float/2addr v3, v4
    float-to-int v3, v3

    invoke-static {v2}, Ljava/lang/Math;->abs(I)I
    move-result v4
    const/16 v5, 0x14
    if-gt v4, v5, :set_moved
    invoke-static {v3}, Ljava/lang/Math;->abs(I)I
    move-result v4
    if-le v4, v5, :check_moved

    :set_moved
    const/4 v4, 0x1
    iput-boolean v4, p0, Lcom/rokori/client/Cork;->moved:Z

    :check_moved
    iget-boolean v4, p0, Lcom/rokori/client/Cork;->moved:Z
    if-eqz v4, :done

    iget v4, p0, Lcom/rokori/client/Cork;->sx:I
    add-int/2addr v2, v4
    iput v2, v1, Landroid/view/WindowManager$LayoutParams;->x:I
    iget v4, p0, Lcom/rokori/client/Cork;->sy:I
    add-int/2addr v3, v4
    iput v3, v1, Landroid/view/WindowManager$LayoutParams;->y:I
    iget-object v2, p0, Lcom/rokori/client/Cork;->wm:Landroid/view/WindowManager;
    iget-object v4, p0, Lcom/rokori/client/Cork;->target:Landroid/view/View;
    invoke-interface {v2, v4, v1}, Landroid/view/ViewManager;->updateViewLayout(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V
    goto :done

    :not_move
    const/4 v2, 0x1
    if-ne v0, v2, :done
    iget-boolean v2, p0, Lcom/rokori/client/Cork;->moved:Z
    if-nez v2, :done
    invoke-static {}, Lcom/roblox/client/ActivityNativeMain;->toggle()V

    :done
    const/4 v0, 0x1
    return v0
.end method
